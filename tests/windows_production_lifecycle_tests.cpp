#include "initzero/production_transaction.hpp"
#include "initzero/production_restore.hpp"
#include "initzero/windows_journal_security.hpp"
#include "initzero/windows_journal_catalog.hpp"
#include "initzero/windows_registry_capture.hpp"
#include "initzero/windows_transaction_lock.hpp"
#include "initzero/windows_file_identity.hpp"
#include <windows.h>
#include <objbase.h>
#include <iostream>
namespace {
using namespace initzero;
struct Key { HKEY h{}; ~Key(){if(h)RegCloseKey(h);} };
RestoreObservation observe(HKEY key,const RegistrySnapshot& expected){
    DWORD type=0,size=0;
    auto rc=RegQueryValueExW(key,expected.value_name.c_str(),nullptr,&type,nullptr,&size);
    if(rc==ERROR_FILE_NOT_FOUND)return RestoreObservation::absent;
    if(rc!=ERROR_SUCCESS)return RestoreObservation::unavailable;
    if(type!=expected.type||size!=expected.bytes.size())return RestoreObservation::conflict;
    std::vector<uint8_t> bytes(size);
    if(RegQueryValueExW(key,expected.value_name.c_str(),nullptr,&type,bytes.data(),&size)!=ERROR_SUCCESS)return RestoreObservation::unavailable;
    return type==expected.type&&size==expected.bytes.size()&&bytes==expected.bytes?RestoreObservation::original_present:RestoreObservation::conflict;
}
}
int main(){
    using namespace initzero;
    std::string error;
    auto fail=[&](int n){std::cerr<<"Lifecycle failure "<<n<<": "<<error<<'\n';return n;};
    GUID g{};wchar_t id[40]{};
    if(FAILED(CoCreateGuid(&g))||!StringFromGUID2(g,id,40))return fail(1);
    auto root=std::filesystem::temp_directory_path()/(std::wstring(L"initZero-lifecycle-")+id);
    auto dir=root/id;
    auto key_name=std::wstring(L"Software\\initZero-Lifecycle-Test-")+id;
    struct Cleanup{std::filesystem::path p;std::wstring key;~Cleanup(){RegDeleteTreeW(HKEY_CURRENT_USER,key.c_str());std::error_code e;std::filesystem::remove_all(p,e);}} cleanup{root,key_name};
    TransactionLock lock;
    if(!lock.acquire(error)||!ensure_private_journal_directory(root,error))return fail(2);
    Key key;DWORD disposition=0;
    if(RegCreateKeyExW(HKEY_CURRENT_USER,key_name.c_str(),0,nullptr,REG_OPTION_NON_VOLATILE,KEY_QUERY_VALUE|KEY_SET_VALUE,nullptr,&key.h,&disposition)!=ERROR_SUCCESS||disposition!=REG_CREATED_NEW_KEY)return fail(3);
    RecoveryRecord r{{L"InertLifecycle",REG_SZ,{65,0,0,0}}},result;
    r.scope=RecoveryScope::production_run;r.transaction_id=id;r.approval={ApprovalStatus::absent};
    wchar_t self[32768]{};auto len=GetModuleFileNameW(nullptr,self,32768);
    FileIdentity identity;
    if(!len||len>=32768||!query_file_identity(self,identity,error)||!current_user_sid(r.owner_sid,error))return fail(4);
    r.executable_path=self;r.executable_id=identity.file_id;r.volume_id=identity.volume;r.executable_size=identity.size;r.executable_last_write=identity.last_write;
    auto write_original=[&]{return RegSetValueExW(key.h,r.original.value_name.c_str(),0,r.original.type,r.original.bytes.data(),static_cast<DWORD>(r.original.bytes.size()))==ERROR_SUCCESS&&RegFlushKey(key.h)==ERROR_SUCCESS;};
    if(!write_original())return fail(5);
    AdoptionConsent consent;
    ProductionBackend b{
        [&](RecoveryRecord& fresh,ProtectionClass& protection,std::vector<ProductionHistory>& history){
            if(!scan_journal_catalog(root,error,r.scope).permits_production_review())return false;
            fresh=r;protection=ProtectionClass::reviewed_nonessential;history.clear();return true;
        },
        [&](const RecoveryRecord& a){return observe(key.h,a.original)==RestoreObservation::original_present;},
        [&](const RecoveryRecord& a){return observe(key.h,a.original)==RestoreObservation::absent;},
        [&](const RecoveryRecord& a){return a.original==r.original&&observe(key.h,a.original)==RestoreObservation::original_present&&RegDeleteValueW(key.h,a.original.value_name.c_str())==ERROR_SUCCESS&&RegFlushKey(key.h)==ERROR_SUCCESS;},
        [&](const RecoveryRecord& a,bool create){
            if(create&&!ensure_private_journal_directory(dir,error))return false;
            return append_journal(dir,a,error,r.scope);
        }
    };
    if(execute_production_adoption(b,consent,result)!=TransactionResult::rejected||observe(key.h,r.original)!=RestoreObservation::original_present)return fail(6);
    if(!consent.approve(r,ProtectionClass::reviewed_nonessential,true)||execute_production_adoption(b,consent,result)!=TransactionResult::completed)return fail(7);
    RecoveryRecord latest;
    if(inspect_journal(dir,latest,error,r.scope)!=JournalStatus::adopted||observe(key.h,r.original)!=RestoreObservation::absent)return fail(8);
    ProductionRestoreBackend restore{
        [&](RecoveryRecord& a){return inspect_journal(dir,a,error,r.scope)==JournalStatus::adopted&&a.transaction_id==r.transaction_id;},
        [&](const RecoveryRecord& a){return observe(key.h,a.original);},
        [&](const RecoveryRecord& a){return a.original==r.original&&observe(key.h,a.original)==RestoreObservation::absent&&write_original();},
        [&](const RecoveryRecord& a){return append_journal(dir,a,error,r.scope);}
    };
    if(execute_production_restore(restore,false,result)!=TransactionResult::rejected)return fail(9);
    const BYTE different[]={66,0,0,0};
    if(RegSetValueExW(key.h,r.original.value_name.c_str(),0,REG_SZ,different,sizeof(different))!=ERROR_SUCCESS)return fail(10);
    if(execute_production_restore(restore,true,result)!=TransactionResult::conflict||observe(key.h,r.original)!=RestoreObservation::conflict)return fail(11);
    if(RegDeleteValueW(key.h,r.original.value_name.c_str())!=ERROR_SUCCESS)return fail(12);
    if(execute_production_restore(restore,true,result)!=TransactionResult::completed||observe(key.h,r.original)!=RestoreObservation::original_present)return fail(13);
    if(inspect_journal(dir,latest,error,r.scope)!=JournalStatus::restored)return fail(14);
    if(execute_production_restore(restore,true,result)!=TransactionResult::rejected)return fail(15);
    return 0;
}
