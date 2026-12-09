#include "initzero/windows_sandbox_coordinator.hpp"
#include "initzero/windows_journal_security.hpp"
#include "initzero/windows_journal_catalog.hpp"
#include "initzero/windows_transaction_lock.hpp"
#include "initzero/windows_registry_capture.hpp"
#include "initzero/adoption.hpp"
#include <windows.h>
#include <objbase.h>
namespace initzero {
namespace {
bool ensure_directory(const std::filesystem::path& p){
    if(p.empty())return false;
    auto attrs=GetFileAttributesW(p.c_str());
    if(attrs!=INVALID_FILE_ATTRIBUTES)return (attrs&FILE_ATTRIBUTE_DIRECTORY)&&!(attrs&FILE_ATTRIBUTE_REPARSE_POINT)&&(p==p.root_path()||ensure_directory(p.parent_path()));
    if(p==p.root_path()||!ensure_directory(p.parent_path()))return false;
    return CreateDirectoryW(p.c_str(),nullptr)!=FALSE;
}
bool guid_id(const std::wstring& id){
    GUID g{};wchar_t canonical[40]{};
    return id.size()==38&&SUCCEEDED(CLSIDFromString(id.c_str(),&g))&&StringFromGUID2(g,canonical,40)&&id==canonical;
}
struct Key{HKEY h{};~Key(){if(h)RegCloseKey(h);}};
RegistrySnapshot inert(){return {L"InertTest",REG_SZ,{65,0,0,0}};}
std::wstring key_name(const std::wstring& id){return L"Software\\initZero-Test-"+id;}
AdoptionBackend backend(HKEY key,const std::filesystem::path& dir,const RecoveryRecord& expected,std::string& error){
    auto observe=[key](RegistrySnapshot& out){
        BYTE bytes[64]{};DWORD type=0,size=sizeof(bytes);
        auto rc=RegQueryValueExW(key,L"InertTest",nullptr,&type,bytes,&size);
        if(rc==ERROR_FILE_NOT_FOUND)return Observation::absent;
        if(rc!=ERROR_SUCCESS)return Observation::unavailable;
        out={L"InertTest",type,std::vector<uint8_t>(bytes,bytes+size)};return Observation::present;
    };
    return {
        observe,
        [key,observe](const RegistrySnapshot& s){RegistrySnapshot a;return s==inert()&&observe(a)==Observation::present&&a==s&&RegDeleteValueW(key,L"InertTest")==ERROR_SUCCESS&&RegFlushKey(key)==ERROR_SUCCESS;},
        [key,observe](const RegistrySnapshot& s){RegistrySnapshot a;return s==inert()&&observe(a)==Observation::absent&&RegSetValueExW(key,L"InertTest",0,s.type,s.bytes.data(),static_cast<DWORD>(s.bytes.size()))==ERROR_SUCCESS&&RegFlushKey(key)==ERROR_SUCCESS;},
        [dir,&error](const RecoveryRecord& r,bool create){return create==(r.stage==JournalStage::captured)&&append_journal(dir,r,error);},
        [expected](const RecoveryRecord& r){return r.scope==RecoveryScope::sandbox&&r.original==inert()&&r.owner_sid==expected.owner_sid&&r.transaction_id==expected.transaction_id&&r.registry_view==64;}
    };
}
}
bool initialize_journal_root(const std::filesystem::path& root,std::string& error){
    TransactionLock lock;if(!lock.acquire(error))return false;
    if(!root.is_absolute()||root.lexically_normal()!=root||GetDriveTypeW(root.root_path().c_str())!=DRIVE_FIXED||!ensure_directory(root)){error="Cannot initialize safe journal root";return false;}
    return scan_journal_catalog(root,error).available;
}
bool initialize_production_journal_root(const std::filesystem::path& root,std::string& error){
    TransactionLock lock;if(!lock.acquire(error))return false;
    if(!root.is_absolute()||root.lexically_normal()!=root||GetDriveTypeW(root.root_path().c_str())!=DRIVE_FIXED||!ensure_directory(root.parent_path())){error="Cannot initialize safe production journal parent";return false;}
    if(!ensure_private_journal_directory(root,error))return false;
    auto catalog=scan_journal_catalog(root,error,RecoveryScope::production_run);
    if(!catalog.permits_production_review()){error="Production journal unavailable or unresolved";return false;}
    return true;
}
bool begin_sandbox_transaction(const std::filesystem::path& root,std::wstring& id,std::string& error){
    TransactionLock lock;if(!lock.acquire(error))return false;
    if(!scan_journal_catalog(root,error).permits_new_transaction()){error="Journal gate blocked; review existing transactions";return false;}
    GUID g{};wchar_t value[40]{};
    if(FAILED(CoCreateGuid(&g))||!StringFromGUID2(g,value,40)){error="Cannot allocate transaction ID";return false;}
    id=value;auto dir=root/id;
    if(!CreateDirectoryW(dir.c_str(),nullptr)){error="Cannot reserve transaction directory";return false;}
    RecoveryRecord r{inert()};r.scope=RecoveryScope::sandbox;r.transaction_id=id;
    if(!current_user_sid(r.owner_sid,error))return false;
    Key key;DWORD disposition=0;
    if(RegCreateKeyExW(HKEY_CURRENT_USER,key_name(id).c_str(),0,nullptr,REG_OPTION_NON_VOLATILE,KEY_QUERY_VALUE|KEY_SET_VALUE|KEY_WOW64_64KEY,nullptr,&key.h,&disposition)!=ERROR_SUCCESS||disposition!=REG_CREATED_NEW_KEY){error="Cannot create unique sandbox key";return false;}
    if(RegSetValueExW(key.h,L"InertTest",0,r.original.type,r.original.bytes.data(),static_cast<DWORD>(r.original.bytes.size()))!=ERROR_SUCCESS||RegFlushKey(key.h)!=ERROR_SUCCESS){error="Cannot initialize sandbox value";return false;}
    auto b=backend(key.h,dir,r,error);
    if(adopt(b,r)!=TransactionResult::completed){error="Sandbox adoption incomplete; retain journal for review";return false;}
    return true;
}
bool restore_sandbox_transaction(const std::filesystem::path& root,const std::wstring& id,std::string& error){
    TransactionLock lock;if(!lock.acquire(error))return false;
    if(!guid_id(id)){error="Invalid transaction GUID";return false;}
    auto catalog=scan_journal_catalog(root,error);if(!catalog.available)return false;
    bool found=false;for(auto const& e:catalog.entries)if(e.transaction_id==id&&e.status==JournalStatus::adopted)found=true;
    if(!found){error="No verified sandbox adoption to restore";return false;}
    RecoveryRecord r;auto dir=root/id;
    if(inspect_journal(dir,r,error)!=JournalStatus::adopted||r.transaction_id!=id||r.original!=inert()){error="Sandbox identity mismatch";return false;}
    Key key;
    if(RegOpenKeyExW(HKEY_CURRENT_USER,key_name(id).c_str(),0,KEY_QUERY_VALUE|KEY_SET_VALUE|KEY_WOW64_64KEY,&key.h)!=ERROR_SUCCESS){error="Sandbox key missing or unavailable";return false;}
    auto b=backend(key.h,dir,r,error);
    if(restore(b,r)!=TransactionResult::completed){error="Sandbox restoration incomplete; retain journal";return false;}
    // Retain the inert restored value and journal as evidence. No startup key is touched.
    return true;
}
}
