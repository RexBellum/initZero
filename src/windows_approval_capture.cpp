#include "initzero/windows_approval_capture.hpp"
#include <windows.h>
#include "initzero/windows_registry_capture.hpp"
namespace initzero {
ApprovalSnapshot capture_user_run_approval(const std::wstring& name){
    if(name.empty()||name.size()>16383||name.find(L'\0')!=std::wstring::npos)return {};
    std::wstring sid;std::string error;if(!current_user_sid(sid,error))return {};
    HKEY user{};if(RegOpenKeyExW(HKEY_USERS,sid.c_str(),0,KEY_QUERY_VALUE|KEY_WOW64_64KEY,&user)!=ERROR_SUCCESS)return {};
    HKEY key{};
    auto status=RegOpenKeyExW(user,L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run",0,KEY_QUERY_VALUE|KEY_WOW64_64KEY,&key);
    RegCloseKey(user);
    if(status==ERROR_FILE_NOT_FOUND)return {ApprovalStatus::absent};
    if(status!=ERROR_SUCCESS)return {};
    struct Guard{HKEY key;~Guard(){RegCloseKey(key);}} guard{key};
    DWORD type=0,size=0;
    status=RegQueryValueExW(key,name.c_str(),nullptr,&type,nullptr,&size);
    if(status==ERROR_FILE_NOT_FOUND)return {ApprovalStatus::absent};
    if(status!=ERROR_SUCCESS||size>65536)return {};
    ApprovalSnapshot out{ApprovalStatus::captured,type,std::vector<uint8_t>(size)};
    DWORD actual=size,actual_type=0;
    if(RegQueryValueExW(key,name.c_str(),nullptr,&actual_type,out.bytes.data(),&actual)!=ERROR_SUCCESS||actual!=size||actual_type!=type)return {};
    auto verify=out.bytes;actual=size;
    if(RegQueryValueExW(key,name.c_str(),nullptr,&actual_type,verify.data(),&actual)!=ERROR_SUCCESS||actual!=size||actual_type!=type||verify!=out.bytes)return {};
    return out;
}
}
