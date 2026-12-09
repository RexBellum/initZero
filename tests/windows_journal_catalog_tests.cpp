#include "initzero/windows_journal_catalog.hpp"
#include "initzero/windows_registry_capture.hpp"
#include "initzero/windows_transaction_lock.hpp"
#include <windows.h>
#include <objbase.h>
int main(){
    using namespace initzero;
    GUID guid{};wchar_t id[40]{};
    if(FAILED(CoCreateGuid(&guid))||!StringFromGUID2(guid,id,40))return 1;
    auto root=std::filesystem::temp_directory_path()/(std::wstring(L"initZero-catalog-")+id);
    std::error_code ec;if(!std::filesystem::create_directory(root,ec))return 2;
    struct Cleanup{std::filesystem::path p;~Cleanup(){std::error_code e;std::filesystem::remove_all(p,e);}} cleanup{root};
    std::string error;TransactionLock lock;if(!lock.acquire(error))return 3;
    if(!scan_journal_catalog(root,error).permits_new_transaction())return 4;
    auto dir=root/id;if(!std::filesystem::create_directory(dir,ec))return 5;
    if(scan_journal_catalog(root,error).permits_new_transaction())return 6;
    RecoveryRecord r{{L"test",1,{65,0,0,0}}};
    if(!current_user_sid(r.owner_sid,error))return 7;
    r.scope=RecoveryScope::sandbox;r.transaction_id=id;
    for(auto stage:{JournalStage::captured,JournalStage::intent_recorded,JournalStage::change_verified,JournalStage::restored}){
        r.stage=stage;if(!append_journal(dir,r,error))return 8;
        if(scan_journal_catalog(root,error).permits_new_transaction()!=(stage==JournalStage::restored))return 9;
    }
    std::filesystem::remove(dir/L"01-intent.izr",ec);
    if(scan_journal_catalog(root,error).permits_new_transaction())return 10;
    return 0;
}
