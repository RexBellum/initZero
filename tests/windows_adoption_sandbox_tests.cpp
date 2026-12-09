#include "initzero/adoption.hpp"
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
    auto file=std::filesystem::temp_directory_path()/(std::wstring(id)+L".izr");
    HKEY key{};DWORD disposition=0;
    if(RegCreateKeyExW(HKEY_CURRENT_USER,key_path.c_str(),0,nullptr,REG_OPTION_NON_VOLATILE,KEY_QUERY_VALUE|KEY_SET_VALUE|KEY_WOW64_64KEY,nullptr,&key,&disposition)!=ERROR_SUCCESS)return 2;
    if(disposition!=REG_CREATED_NEW_KEY){RegCloseKey(key);return 3;}
    struct Cleanup{HKEY key;std::wstring path;std::filesystem::path file;~Cleanup(){RegCloseKey(key);RegDeleteKeyExW(HKEY_CURRENT_USER,path.c_str(),KEY_WOW64_64KEY,0);std::error_code ec;std::filesystem::remove(file,ec);}} cleanup{key,key_path,file};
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
            return save_recovery_record(file,r,create,error)&&load_recovery_record(file,verified,error)&&verified.original==r.original&&verified.stage==r.stage&&verified.owner_sid==r.owner_sid&&verified.registry_view==r.registry_view&&verified.scope==r.scope&&verified.transaction_id==r.transaction_id;
        },
        [&](const RecoveryRecord& r){return r.scope==RecoveryScope::sandbox&&r.transaction_id==id&&r.owner_sid==record.owner_sid&&r.original==original&&r.registry_view==64;}
    };
    if(adopt(backend,record)!=TransactionResult::completed)return 6;
    RecoveryRecord loaded;if(!load_recovery_record(file,loaded,error)||loaded.stage!=JournalStage::change_verified)return 7;
    if(restore(backend,loaded)!=TransactionResult::completed)return 8;
    RegistrySnapshot actual;if(observe(actual)!=Observation::present||actual!=original)return 9;
    return 0;
}
