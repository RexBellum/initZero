#include "initzero/windows_journal.hpp"
#include "initzero/windows_journal_security.hpp"
#include "initzero/windows_recovery_storage.hpp"
#include "initzero/windows_registry_capture.hpp"
#include <windows.h>
#include <array>
namespace initzero {
namespace {
constexpr std::array<const wchar_t*,4> names={L"00-captured.izr",L"01-intent.izr",L"02-verified.izr",L"03-restored.izr"};
bool safe_directory(const std::filesystem::path& p){
    if(!p.is_absolute()||GetDriveTypeW(p.root_path().c_str())!=DRIVE_FIXED||p.lexically_normal()!=p)return false;
    for(auto q=p;!q.empty();q=q.parent_path()){
        auto attrs=GetFileAttributesW(q.c_str());
        if(attrs==INVALID_FILE_ATTRIBUTES||!(attrs&FILE_ATTRIBUTE_DIRECTORY)||(attrs&FILE_ATTRIBUTE_REPARSE_POINT))return false;
        if(q==q.root_path())break;
    }
    return true;
}
bool same(const RecoveryRecord& a,const RecoveryRecord& b){
    return a.original==b.original&&a.owner_sid==b.owner_sid&&a.registry_view==b.registry_view&&a.scope==b.scope&&a.transaction_id==b.transaction_id&&a.approval==b.approval&&a.executable_path==b.executable_path&&a.executable_id==b.executable_id&&a.volume_id==b.volume_id&&a.executable_size==b.executable_size&&a.executable_last_write==b.executable_last_write;
}
bool owned(const RecoveryRecord& r,const std::wstring& sid,RecoveryScope scope){
    return (scope==RecoveryScope::sandbox||scope==RecoveryScope::production_run)&&r.scope==scope&&r.owner_sid==sid&&r.registry_view==64&&!r.transaction_id.empty();
}
}
JournalStatus inspect_journal(const std::filesystem::path& directory,RecoveryRecord& latest,std::string& error,RecoveryScope scope){
    auto fail=[&](const char* msg){error=msg;return JournalStatus::invalid;};
    if(scope!=RecoveryScope::sandbox&&scope!=RecoveryScope::production_run)return fail("Unsupported journal scope");
    if(!safe_directory(directory))return fail("Unsafe or unavailable journal directory");
    std::wstring sid;if(!current_user_sid(sid,error))return JournalStatus::invalid;
    if(scope==RecoveryScope::production_run&&!verify_private_journal_object(directory,error))return JournalStatus::invalid;
    // Fail closed on unknown artifacts, including an interrupted temporary write.
    std::error_code ec;
    for(std::filesystem::directory_iterator it(directory,ec),end;!ec&&it!=end;it.increment(ec)){
        bool known=false;for(auto n:names)if(it->path().filename()==n)known=true;
        if(!known)return fail("Unexpected journal artifact");
    }
    if(ec)return fail("Cannot enumerate journal");
    RecoveryRecord previous;int count=0;bool gap=false;
    for(size_t i=0;i<names.size();++i){
        auto path=directory/names[i];
        auto attrs=GetFileAttributesW(path.c_str());
        if(attrs==INVALID_FILE_ATTRIBUTES){
            auto code=GetLastError();if(code!=ERROR_FILE_NOT_FOUND)return fail("Cannot inspect journal stage");
            gap=true;continue;
        }
        if(gap||(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return fail("Invalid journal sequence");
        if(scope==RecoveryScope::production_run&&!verify_private_journal_object(path,error))return JournalStatus::invalid;
        RecoveryRecord next;
        if(!load_recovery_record(path,next,error)||!owned(next,sid,scope)||static_cast<size_t>(next.stage)!=i||(count&&!same(previous,next)))return fail("Journal identity or stage mismatch");
        previous=std::move(next);++count;
    }
    error.clear();
    if(!count)return JournalStatus::empty;
    latest=std::move(previous);
    return count<3?JournalStatus::incomplete:count==3?JournalStatus::adopted:JournalStatus::restored;
}
bool append_journal(const std::filesystem::path& directory,const RecoveryRecord& record,std::string& error,RecoveryScope scope){
    RecoveryRecord previous;auto status=inspect_journal(directory,previous,error,scope);
    if(status==JournalStatus::invalid)return false;
    std::wstring sid;if(!current_user_sid(sid,error))return false;
    auto stage=static_cast<size_t>(record.stage);
    if(!owned(record,sid,scope)||stage>=names.size()||
       (status==JournalStatus::empty?stage!=0:(!same(previous,record)||stage!=static_cast<size_t>(previous.stage)+1))){
        error="Journal transition rejected";return false;
    }
    if(!save_recovery_record(directory/names[stage],record,true,error))return false;
    RecoveryRecord verified;
    if(inspect_journal(directory,verified,error,scope)==JournalStatus::invalid||verified.stage!=record.stage||!same(verified,record)){error="Journal verification failed";return false;}
    return true;
}
}
