#include "initzero/windows_registry_capture.hpp"
#include <windows.h>
#include <objbase.h>
int main(){
    std::wstring sid;std::string error;
    if(!initzero::current_user_sid(sid,error)||!sid.starts_with(L"S-1-"))return 1;
    initzero::RegistrySnapshot result;
    if(initzero::capture_user_run(L"",result,error)!=initzero::CaptureStatus::unavailable)return 2;
    GUID id{};wchar_t name[40]{};
    if(FAILED(CoCreateGuid(&id))||!StringFromGUID2(id,name,40))return 3;
    auto status=initzero::capture_user_run(name,result,error);
    if(status!=initzero::CaptureStatus::absent||!result.value_name.empty())return 4;
    return 0;
}
