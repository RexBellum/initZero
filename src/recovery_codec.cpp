#include "initzero/recovery_codec.hpp"
#include <istream>
#include <ostream>
#include <sstream>
#include <algorithm>
namespace initzero {
namespace {
constexpr size_t limit=65536;
bool valid(const RecoveryRecord& r){
    if(r.original.value_name.empty()||r.original.value_name.size()>16383||r.original.bytes.empty()||r.original.bytes.size()>limit)return false;
    if(r.original.type!=1&&r.original.type!=2)return false;
    if(r.stage!=JournalStage::captured&&r.stage!=JournalStage::intent_recorded&&r.stage!=JournalStage::change_verified&&r.stage!=JournalStage::restored)return false;
    for(auto c:r.original.value_name)if(c==0||static_cast<uint32_t>(c)>0xffff)return false;
    if(r.registry_view!=64||r.owner_sid.size()>184)return false;
    if(!r.owner_sid.empty()&&!r.owner_sid.starts_with(L"S-1-"))return false;
    for(auto c:r.owner_sid)if(!((c>=L'0'&&c<=L'9')||c==L'S'||c==L'-'))return false;
    if(r.scope!=RecoveryScope::legacy&&r.scope!=RecoveryScope::user_run_backup&&r.scope!=RecoveryScope::sandbox&&r.scope!=RecoveryScope::production_run)return false;
    if(r.scope!=RecoveryScope::legacy&&r.owner_sid.empty())return false;
    if(r.scope==RecoveryScope::user_run_backup&&r.stage!=JournalStage::captured)return false;
    if(r.scope==RecoveryScope::sandbox||r.scope==RecoveryScope::production_run){
        if(r.transaction_id.empty()||r.transaction_id.size()>64)return false;
        for(auto c:r.transaction_id)if(!((c>=L'0'&&c<=L'9')||(c>=L'a'&&c<=L'f')||(c>=L'A'&&c<=L'F')||c==L'-'||c==L'{'||c==L'}'))return false;
    }else if(!r.transaction_id.empty())return false;
    const auto& a=r.approval;
    if(a.status==ApprovalStatus::captured){
        if((r.scope!=RecoveryScope::user_run_backup&&r.scope!=RecoveryScope::production_run)||a.bytes.empty()||a.bytes.size()>limit)return false;
    }else if(a.status==ApprovalStatus::absent||a.status==ApprovalStatus::unavailable){
        if(a.type||!a.bytes.empty())return false;
        if(a.status==ApprovalStatus::absent&&r.scope!=RecoveryScope::user_run_backup&&r.scope!=RecoveryScope::production_run)return false;
    }else return false;
    bool has_id=std::any_of(r.executable_id.begin(),r.executable_id.end(),[](auto b){return b!=0;});
    if(r.scope==RecoveryScope::production_run){
        if(r.original.type!=1||r.approval.status==ApprovalStatus::unavailable||r.executable_path.size()<4||r.executable_path.size()>32767||r.executable_path[1]!=L':'||r.executable_path[2]!=L'\\'||!has_id||!r.executable_size)return false;
        for(auto c:r.executable_path)if(c==0||static_cast<uint32_t>(c)>0xffff)return false;
    }else if(!r.executable_path.empty()||has_id||r.volume_id||r.executable_size||r.executable_last_write)return false;
    return true;
}
void put(std::ostream& out,uint32_t v){for(int i=0;i<4;++i)out.put(static_cast<char>((v>>(8*i))&255));}
bool get(std::istream& in,uint32_t& v){v=0;for(int i=0;i<4;++i){auto c=in.get();if(c==std::char_traits<char>::eof())return false;v|=static_cast<uint32_t>(c)<<(8*i);}return true;}
}
bool write_recovery(std::ostream& out,const RecoveryRecord& r,std::string& error){
    if(!valid(r)){error="Invalid recovery record";return false;}
    out.write("IZR5",4);put(out,static_cast<uint32_t>(r.stage));put(out,r.original.type);
    put(out,static_cast<uint32_t>(r.original.value_name.size()));put(out,static_cast<uint32_t>(r.original.bytes.size()));
    for(auto c:r.original.value_name)put(out,static_cast<uint32_t>(c));
    out.write(reinterpret_cast<const char*>(r.original.bytes.data()),static_cast<std::streamsize>(r.original.bytes.size()));
    put(out,r.registry_view);put(out,static_cast<uint32_t>(r.owner_sid.size()));
    for(auto c:r.owner_sid)put(out,static_cast<uint32_t>(c));
    put(out,static_cast<uint32_t>(r.scope));put(out,static_cast<uint32_t>(r.transaction_id.size()));
    for(auto c:r.transaction_id)put(out,static_cast<uint32_t>(c));
    put(out,static_cast<uint32_t>(r.approval.status));put(out,r.approval.type);put(out,static_cast<uint32_t>(r.approval.bytes.size()));
    if(!r.approval.bytes.empty())out.write(reinterpret_cast<const char*>(r.approval.bytes.data()),static_cast<std::streamsize>(r.approval.bytes.size()));
    put(out,static_cast<uint32_t>(r.executable_path.size()));
    for(auto c:r.executable_path)put(out,static_cast<uint32_t>(c));
    out.write(reinterpret_cast<const char*>(r.executable_id.data()),16);
    for(auto v:{r.volume_id,r.executable_size,r.executable_last_write}){put(out,static_cast<uint32_t>(v));put(out,static_cast<uint32_t>(v>>32));}
    if(!out){error="Recovery write failed";return false;}error.clear();return true;
}
bool read_recovery(std::istream& in,RecoveryRecord& r,std::string& error){
    auto fail=[&]{error="Invalid or truncated recovery record";return false;};
    char magic[4];if(!in.read(magic,4))return fail();
    auto version=std::string(magic,4);if(version!="IZR1"&&version!="IZR2"&&version!="IZR3"&&version!="IZR4"&&version!="IZR5")return fail();
    uint32_t stage,type,name_size,bytes;
    if(!get(in,stage)||!get(in,type)||!get(in,name_size)||!get(in,bytes)||stage>3||name_size==0||name_size>16383||bytes==0||bytes>limit)return fail();
    RecoveryRecord temp;temp.stage=static_cast<JournalStage>(stage);temp.original.type=type;
    for(uint32_t i=0;i<name_size;++i){uint32_t c;if(!get(in,c)||c==0||c>0xffff)return fail();temp.original.value_name.push_back(static_cast<wchar_t>(c));}
    temp.original.bytes.resize(bytes);
    if(!in.read(reinterpret_cast<char*>(temp.original.bytes.data()),bytes))return fail();
    if(version=="IZR2"||version=="IZR3"||version=="IZR4"||version=="IZR5"){uint32_t count;if(!get(in,temp.registry_view)||!get(in,count)||count>184)return fail();for(uint32_t i=0;i<count;++i){uint32_t c;if(!get(in,c)||c>127)return fail();temp.owner_sid.push_back(static_cast<wchar_t>(c));}}
    if(version=="IZR3"||version=="IZR4"||version=="IZR5"){uint32_t scope,count;if(!get(in,scope)||scope>(version=="IZR5"?3u:2u)||!get(in,count)||count>64)return fail();temp.scope=static_cast<RecoveryScope>(scope);for(uint32_t i=0;i<count;++i){uint32_t c;if(!get(in,c)||c>127)return fail();temp.transaction_id.push_back(static_cast<wchar_t>(c));}}
    if(version=="IZR4"||version=="IZR5"){uint32_t status,count;if(!get(in,status)||status>2||!get(in,temp.approval.type)||!get(in,count)||count>limit)return fail();temp.approval.status=static_cast<ApprovalStatus>(status);temp.approval.bytes.resize(count);if(count&&!in.read(reinterpret_cast<char*>(temp.approval.bytes.data()),count))return fail();}
    if(version=="IZR5"){
        uint32_t count;if(!get(in,count)||count>32767)return fail();
        for(uint32_t i=0;i<count;++i){uint32_t c;if(!get(in,c)||!c||c>0xffff)return fail();temp.executable_path.push_back(static_cast<wchar_t>(c));}
        if(!in.read(reinterpret_cast<char*>(temp.executable_id.data()),16))return fail();
        for(auto* v:{&temp.volume_id,&temp.executable_size,&temp.executable_last_write}){uint32_t lo,hi;if(!get(in,lo)||!get(in,hi))return fail();*v=static_cast<uint64_t>(lo)|(static_cast<uint64_t>(hi)<<32);}
    }
    if(in.peek()!=std::char_traits<char>::eof()||in.bad()||!valid(temp))return fail();
    r=std::move(temp);error.clear();return true;
}
}
