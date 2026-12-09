#include "initzero/windows_registry_capture.hpp"
#include <windows.h>
#include <sddl.h>
namespace initzero {
bool current_user_sid(std::wstring& sid,std::string& error){
    HANDLE thread_token{};
    if(OpenThreadToken(GetCurrentThread(),TOKEN_QUERY,TRUE,&thread_token)){CloseHandle(thread_token);error="Impersonation unsupported";return false;}
    if(GetLastError()!=ERROR_NO_TOKEN){error="Cannot verify thread identity";return false;}
    HANDLE token{};
    if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token)){error="Cannot query process token";return false;}
    DWORD size=0;GetTokenInformation(token,TokenUser,nullptr,0,&size);
    if(!size||size>65536){CloseHandle(token);error="Invalid token size";return false;}
    std::vector<BYTE> data(size);
    bool ok=GetTokenInformation(token,TokenUser,data.data(),size,&size)!=FALSE;
    CloseHandle(token);
    if(!ok){error="Cannot read token user";return false;}
    LPWSTR value=nullptr;
    if(!ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(data.data())->User.Sid,&value)){error="Cannot format SID";return false;}
    sid=value;LocalFree(value);error.clear();return true;
}
CaptureStatus capture_user_run(const std::wstring& name,RegistrySnapshot& result,std::string& error){
    auto fail=[&](const char* msg){error=msg;return CaptureStatus::unavailable;};
    if(name.empty()||name.size()>16383||name.find(L'\0')!=std::wstring::npos)return fail("Invalid value name");
    std::wstring sid;if(!current_user_sid(sid,error))return CaptureStatus::unavailable;
    HKEY user{};
    if(RegOpenKeyExW(HKEY_USERS,sid.c_str(),0,KEY_QUERY_VALUE|KEY_WOW64_64KEY,&user)!=ERROR_SUCCESS)return fail("Cannot open process user hive");
    HKEY key{};
    auto status=RegOpenKeyExW(user,L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",0,KEY_QUERY_VALUE|KEY_WOW64_64KEY,&key);
    RegCloseKey(user);
    if(status==ERROR_FILE_NOT_FOUND){error.clear();return CaptureStatus::absent;}
    if(status!=ERROR_SUCCESS)return fail("Cannot open Run key");
    struct Guard{HKEY h;~Guard(){RegCloseKey(h);}} guard{key};
    DWORD type=0,size=0;
    status=RegQueryValueExW(key,name.c_str(),nullptr,&type,nullptr,&size);
    if(status==ERROR_FILE_NOT_FOUND){error.clear();return CaptureStatus::absent;}
    if(status!=ERROR_SUCCESS||size==0||size>65536||(type!=REG_SZ&&type!=REG_EXPAND_SZ))return fail("Unsupported or unavailable Run value");
    RegistrySnapshot temp{name,type,std::vector<uint8_t>(size)};
    DWORD actual=size,actual_type=0;
    status=RegQueryValueExW(key,name.c_str(),nullptr,&actual_type,temp.bytes.data(),&actual);
    if(status!=ERROR_SUCCESS||actual!=size||actual_type!=type)return fail("Run value changed during capture");
    std::vector<uint8_t> verify(size);actual=size;
    status=RegQueryValueExW(key,name.c_str(),nullptr,&actual_type,verify.data(),&actual);
    if(status!=ERROR_SUCCESS||actual!=size||actual_type!=type||verify!=temp.bytes)return fail("Run value changed during verification");
    result=std::move(temp);error.clear();return CaptureStatus::found;
}
}
