#include "initzero/adoption.hpp"
#include "initzero/windows_journal.hpp"
#include "initzero/windows_transaction_lock.hpp"
#include "initzero/windows_recovery_storage.hpp"
#include "initzero/windows_registry_capture.hpp"
#include <windows.h>
#include <objbase.h>
int main(){
    using namespace initzero;
    GUID guid{};wchar_t id[40]{};
    if(FAILED(CoCreateGuid(&guid))||!StringFromGUID2(guid,id,40))return 1;
    // Never use the Run key. A unique disposable key and inert string only.
    auto key_path=std::wstring(L"Software\\initZero-Test-")+id;
    auto file=std::filesystem::temp_directory_path()/(std::wstring(L"initZero-adoption-")+id);
    std::string lock_error;TransactionLock lock;if(!lock.acquire(lock_error))return 10;
    std::error_code dir_error;if(!std::filesystem::create_directory(file,dir_error))return 11;
    struct DirectoryCleanup{std::filesystem::path p;~DirectoryCleanup(){std::error_code ec;std::filesystem::remove_all(p,ec);}} directory_cleanup{file};
    HKEY key{};DWORD disposition=0;
    if(RegCreateKeyExW(HKEY_CURRENT_USER,key_path.c_str(),0,nullptr,REG_OPTION_NON_VOLATILE,KEY_QUERY_VALUE|KEY_SET_VALUE|KEY_WOW64_64KEY,nullptr,&key,&disposition)!=ERROR_SUCCESS)return 2;
    if(disposition!=REG_CREATED_NEW_KEY){RegCloseKey(key);return 3;}
    struct Cleanup{HKEY key;std::wstring path;std::filesystem::path file;~Cleanup(){RegCloseKey(key);RegDeleteKeyExW(HKEY_CURRENT_USER,path.c_str(),KEY_WOW64_64KEY,0);std::error_code ec;std::filesystem::remove_all(file,ec);}} cleanup{key,key_path,file};
    RecoveryRecord record{{L"InertTest",REG_SZ,{65,0,0,0}}};
    std::string error;if(!current_user_sid(record.owner_sid,error))return 4;
    record.scope=RecoveryScope::sandbox;record.transaction_id=id;
    auto original=record.original;
    auto set=[&](const RegistrySnapshot& s){return RegSetValueExW(key,s.value_name.c_str(),0,s.type,s.bytes.data(),static_cast<DWORD>(s.bytes.size()))==ERROR_SUCCESS;};
    if(!set(original))return 5;
    auto observe=[&](RegistrySnapshot& out){
        BYTE buffer[64]{};DWORD size=sizeof(buffer),type=0;
        auto status=RegQueryValueExW(key,original.value_name.c_str(),nullptr,&type,buffer,&size);
        if(status==ERROR_FILE_NOT_FOUND)return Observation::absent;
        if(status!=ERROR_SUCCESS)return Observation::unavailable;
        out={original.value_name,type,std::vector<uint8_t>(buffer,buffer+size)};return Observation::present;
    };
    AdoptionBackend backend{
        observe,
        [&](const RegistrySnapshot& s){RegistrySnapshot actual;return observe(actual)==Observation::present&&actual==s&&RegDeleteValueW(key,s.value_name.c_str())==ERROR_SUCCESS;},
        [&](const RegistrySnapshot& s){RegistrySnapshot actual;return observe(actual)==Observation::absent&&set(s);},
        [&](const RecoveryRecord& r,bool create){
            RecoveryRecord verified;
            return (create==(r.stage==JournalStage::captured))&&append_journal(file,r,error)&&inspect_journal(file,verified,error)!=JournalStatus::invalid&&verified.stage==r.stage;
        },
        [&](const RecoveryRecord& r){return r.scope==RecoveryScope::sandbox&&r.transaction_id==id&&r.owner_sid==record.owner_sid&&r.original==original&&r.registry_view==64;}
    };
    if(adopt(backend,record)!=TransactionResult::completed)return 6;
    RecoveryRecord loaded;if(inspect_journal(file,loaded,error)!=JournalStatus::adopted||loaded.stage!=JournalStage::change_verified)return 7;
    if(restore(backend,loaded)!=TransactionResult::completed)return 8;
    RegistrySnapshot actual;if(observe(actual)!=Observation::present||actual!=original)return 9;
    if(inspect_journal(file,loaded,error)!=JournalStatus::restored)return 12;
    return 0;
}
