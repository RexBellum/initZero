#include "initzero/windows_journal.hpp"
#include "initzero/windows_registry_capture.hpp"
#include "initzero/windows_transaction_lock.hpp"
#include <windows.h>
#include <objbase.h>
#include <fstream>
int main(){
    using namespace initzero;
    GUID guid{};wchar_t id[40]{};
    if(FAILED(CoCreateGuid(&guid))||!StringFromGUID2(guid,id,40))return 1;
    auto dir=std::filesystem::temp_directory_path()/(std::wstring(L"initZero-journal-")+id);
    std::error_code ec;if(!std::filesystem::create_directory(dir,ec))return 2;
    struct Cleanup{std::filesystem::path p;~Cleanup(){std::error_code e;std::filesystem::remove_all(p,e);}} cleanup{dir};
    std::string error;TransactionLock lock;if(!lock.acquire(error))return 3;
    RecoveryRecord r{{L"test",1,{65,0,0,0}}},latest;
    if(!current_user_sid(r.owner_sid,error))return 4;
    r.scope=RecoveryScope::sandbox;r.transaction_id=id;
    if(inspect_journal(dir,latest,error)!=JournalStatus::empty)return 5;
    if(!append_journal(dir,r,error)||append_journal(dir,r,error))return 6;
    r.stage=JournalStage::intent_recorded;
    if(!append_journal(dir,r,error)||inspect_journal(dir,latest,error)!=JournalStatus::incomplete)return 7;
    r.stage=JournalStage::change_verified;
    auto wrong=r;wrong.original.bytes[0]=66;if(append_journal(dir,wrong,error))return 8;
    if(!append_journal(dir,r,error)||inspect_journal(dir,latest,error)!=JournalStatus::adopted)return 9;
    r.stage=JournalStage::restored;
    if(!append_journal(dir,r,error)||inspect_journal(dir,latest,error)!=JournalStatus::restored)return 10;
    std::filesystem::remove(dir/L"01-intent.izr",ec);
    if(inspect_journal(dir,latest,error)!=JournalStatus::invalid)return 11;
    return 0;
}
