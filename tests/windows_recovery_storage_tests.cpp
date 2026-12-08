#include "initzero/windows_recovery_storage.hpp"
#include <windows.h>
#include <objbase.h>
#include <fstream>
int main(){
    using namespace initzero;
    GUID id{};wchar_t name[40]{};
    if(FAILED(CoCreateGuid(&id))||!StringFromGUID2(id,name,40))return 1;
    auto path=std::filesystem::temp_directory_path()/(std::wstring(name)+L".izr");
    struct Cleanup{std::filesystem::path p;~Cleanup(){std::error_code ec;std::filesystem::remove(p,ec);}} cleanup{path};
    RecoveryRecord r{{L"synthetic-test",1,{65,0,0,0}},JournalStage::captured},loaded;
    std::string error;
    if(!save_recovery_record(path,r,true,error))return 2;
    if(save_recovery_record(path,r,true,error))return 3;
    if(!load_recovery_record(path,loaded,error)||loaded.original!=r.original||loaded.stage!=r.stage)return 4;
    {std::ofstream corrupt(path,std::ios::binary|std::ios::trunc);corrupt<<"invalid";}
    if(load_recovery_record(path,loaded,error)||loaded.original!=r.original)return 5;
    return 0;
}
