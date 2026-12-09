#include "initzero/windows_protection.hpp"
#include "initzero/windows_service_protection.hpp"
#include "initzero/windows_file_identity.hpp"
#include <windows.h>
#include <filesystem>
namespace initzero {
namespace {
bool under(const std::wstring& path,std::wstring root){
    while(!root.empty()&&root.back()==L'\\')root.pop_back();
    return !root.empty()&&path.size()>=root.size()&&CompareStringOrdinal(path.data(),static_cast<int>(root.size()),root.data(),static_cast<int>(root.size()),TRUE)==CSTR_EQUAL&&(path.size()==root.size()||path[root.size()]==L'\\');
}
}
ProtectionReview screen_application_protection(const std::wstring& path){
    auto unknown=[](const wchar_t* why){return ProtectionReview{ProtectionClass::unknown,why};};
    if(path.empty()||path.find(L'\0')!=std::wstring::npos)return unknown(L"Invalid executable path");
    std::filesystem::path p(path);
    if(!p.is_absolute()||p.lexically_normal()!=p||path.find(L':',2)!=std::wstring::npos)return unknown(L"Noncanonical executable path");
    wchar_t windows[32768]{};
    auto n=GetSystemWindowsDirectoryW(windows,32768);
    if(!n||n>=32768)return unknown(L"Windows directory unavailable");
    if(under(path,windows))return {ProtectionClass::protected_app,L"Windows system directory"};
    for(auto q=p;!q.empty();q=q.parent_path()){
        auto attrs=GetFileAttributesW(q.c_str());
        if(attrs==INVALID_FILE_ATTRIBUTES||(attrs&FILE_ATTRIBUTE_REPARSE_POINT))return unknown(L"Path unavailable or contains a reparse point");
        if(q==q.root_path())break;
    }
    FileIdentity identity;std::string error;
    if(!query_file_identity(path,identity,error))return unknown(L"Executable identity unavailable");
    auto service=screen_service_executable(path);
    if(service==ServiceEvidence::matched)return {ProtectionClass::protected_app,L"Registered Windows service executable"};
    if(service==ServiceEvidence::unavailable)return unknown(L"Service executable inventory incomplete");
    // Never promote a file solely because its path is outside Windows.
    return {ProtectionClass::unknown,L"No trusted nonessential classification; explicit policy review required",true};
}
}
