#include "initzero/windows_journal_catalog.hpp"
#include "initzero/windows_journal_security.hpp"
#include "initzero/windows_transaction_lock.hpp"
#include "initzero/windows_registry_capture.hpp"
#include <windows.h>
#include <objbase.h>
#include <iostream>
int main(){
    using namespace initzero;
    GUID g{};wchar_t id[40]{};
    if(FAILED(CoCreateGuid(&g))||!StringFromGUID2(g,id,40))return 1;
    auto root=std::filesystem::temp_directory_path()/(std::wstring(L"initZero-production-test-")+id);
    auto dir=root/id;std::error_code ec;
    std::string setup_error;
    if(!ensure_private_journal_directory(root,setup_error)||!ensure_private_journal_directory(dir,setup_error)){std::cerr<<setup_error<<'\n';return 2;}
    struct Cleanup{std::filesystem::path p;~Cleanup(){std::error_code e;std::filesystem::remove_all(p,e);}} cleanup{root};
    TransactionLock lock;std::string error;if(!lock.acquire(error))return 3;
    RecoveryRecord r{{L"Synthetic",1,{65,0,0,0}}},latest;
    if(!current_user_sid(r.owner_sid,error))return 4;
    r.scope=RecoveryScope::production_run;r.transaction_id=id;r.approval={ApprovalStatus::absent};
    r.executable_path=L"C:\\Synthetic.exe";r.executable_id[0]=1;r.executable_size=1;
    if(append_journal(dir,r,error))return 5;
    if(!append_journal(dir,r,error,r.scope)){std::cerr<<error<<'\n';return 6;}
    if(inspect_journal(dir,latest,error)!=JournalStatus::invalid)return 7;
    if(scan_journal_catalog(root,error,r.scope).permits_production_review())return 8;
    r.stage=JournalStage::intent_recorded;
    auto altered=r;altered.executable_id[0]=2;
    if(append_journal(dir,altered,error,r.scope)||!append_journal(dir,r,error,r.scope))return 9;
    r.stage=JournalStage::change_verified;
    if(!append_journal(dir,r,error,r.scope))return 10;
    auto catalog=scan_journal_catalog(root,error,r.scope);
    if(!catalog.permits_production_review()||catalog.permits_new_transaction())return 11;
    r.stage=JournalStage::restored;
    if(!append_journal(dir,r,error,r.scope)||inspect_journal(dir,latest,error,r.scope)!=JournalStatus::restored)return 12;
    return 0;
}
