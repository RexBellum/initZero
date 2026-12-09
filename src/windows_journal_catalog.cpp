#include "initzero/windows_journal_catalog.hpp"
#include "initzero/windows_journal_security.hpp"
#include <windows.h>
#include <shlobj.h>
#include <set>
namespace initzero {
namespace {
bool guid_name(const std::wstring& s){
    if(s.size()!=38||s.front()!=L'{'||s.back()!=L'}')return false;
    for(size_t i=1;i<37;++i){
        auto c=s[i];
        if(i==9||i==14||i==19||i==24){if(c!=L'-')return false;}
        else if(!((c>=L'0'&&c<=L'9')||(c>=L'a'&&c<=L'f')||(c>=L'A'&&c<=L'F')))return false;
    }
    return true;
}
}
bool JournalCatalog::permits_new_transaction() const{
    if(!available)return false;
    for(auto const& e:entries)if(e.status!=JournalStatus::restored)return false;
    return true;
}
bool JournalCatalog::permits_production_review() const{
    if(!available)return false;
    for(auto const& e:entries)if(e.status!=JournalStatus::restored&&e.status!=JournalStatus::adopted)return false;
    return true;
}
bool default_production_journal_root(std::filesystem::path& root,std::string& error){
    if(!default_journal_root(root,error))return false;
    root.replace_filename(L"ProductionJournal");return true;
}
bool default_journal_root(std::filesystem::path& root,std::string& error){
    PWSTR raw=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&raw))){error="Cannot locate local application data";return false;}
    root=std::filesystem::path(raw)/L"Bellum Labs"/L"initZero"/L"Journal";CoTaskMemFree(raw);error.clear();return true;
}
JournalCatalog scan_journal_catalog(const std::filesystem::path& root,std::string& error,RecoveryScope scope){
    JournalCatalog out;
    auto fail=[&](const char* msg){error=msg;return out;};
    if(scope!=RecoveryScope::sandbox&&scope!=RecoveryScope::production_run)return fail("Unsupported catalog scope");
    if(!root.is_absolute()||root.lexically_normal()!=root||GetDriveTypeW(root.root_path().c_str())!=DRIVE_FIXED)return fail("Unsafe journal root");
    for(auto p=root;!p.empty();p=p.parent_path()){
        auto attrs=GetFileAttributesW(p.c_str());
        if(attrs==INVALID_FILE_ATTRIBUTES)return fail("Journal root not initialized or inaccessible");
        if(!(attrs&FILE_ATTRIBUTE_DIRECTORY)||(attrs&FILE_ATTRIBUTE_REPARSE_POINT))return fail("Unsafe journal directory");
        if(p==p.root_path())break;
    }
    if(scope==RecoveryScope::production_run&&!verify_private_journal_object(root,error))return out;
    std::error_code ec;
    for(std::filesystem::directory_iterator it(root,ec),end;!ec&&it!=end;it.increment(ec)){
        if(out.entries.size()>=4096)return fail("Journal catalog limit exceeded");
        auto name=it->path().filename().wstring();
        if(!guid_name(name))return fail("Unexpected journal directory name");
        RecoveryRecord record;std::string detail;
        auto status=inspect_journal(it->path(),record,detail,scope);
        if(status!=JournalStatus::empty&&status!=JournalStatus::invalid&&record.transaction_id!=name)status=JournalStatus::invalid;
        out.entries.push_back({name,status});
    }
    if(ec)return fail("Journal enumeration failed");
    out.available=true;error.clear();return out;
}
}
