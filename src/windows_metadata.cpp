#include "initzero/windows_metadata.hpp"
#include <windows.h>
#include <wintrust.h>
#include <softpub.h>
#include <vector>
#include <cwchar>
namespace initzero {
namespace {
struct Translation { WORD language, codepage; };
std::wstring field(const std::vector<BYTE>& data, Translation t, const wchar_t* key) {
    wchar_t query[128]{};
    if(swprintf_s(query,L"\\StringFileInfo\\%04x%04x\\%ls",unsigned(t.language),unsigned(t.codepage),key)<0) return {};
    void* value=nullptr; UINT count=0;
    if(!VerQueryValueW(data.data(),query,&value,&count) || !value || !count) return {};
    const auto* str=static_cast<const wchar_t*>(value);
    return std::wstring(str,count-(str[count-1]==L'\0'?1:0));
}
}
FileMetadata inspect_executable(const std::wstring& path) {
    FileMetadata out;
    if(path.size()<3 || path[1]!=L':' || path[2]!=L'\\' || GetDriveTypeW(path.substr(0,3).c_str())!=DRIVE_FIXED) return out;
    DWORD attrs=GetFileAttributesW(path.c_str());
    if(attrs==INVALID_FILE_ATTRIBUTES || (attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))) return out;
    DWORD ignored=0, size=GetFileVersionInfoSizeW(path.c_str(),&ignored);
    if(size && size<=16*1024*1024) {
        std::vector<BYTE> data(size);
        if(GetFileVersionInfoW(path.c_str(),0,size,data.data())) {
            void* raw=nullptr; UINT bytes=0;
            if(VerQueryValueW(data.data(),L"\\VarFileInfo\\Translation",&raw,&bytes) && raw) {
                auto translations=static_cast<const Translation*>(raw);
                for(UINT i=0;i<bytes/sizeof(Translation);++i) {
                    if(out.company.empty()) out.company=field(data,translations[i],L"CompanyName");
                    if(out.product.empty()) out.product=field(data,translations[i],L"ProductName");
                    if(!out.company.empty() && !out.product.empty()) break;
                }
            }
        }
    }
    WINTRUST_FILE_INFO file{}; file.cbStruct=sizeof(file); file.pcwszFilePath=path.c_str();
    WINTRUST_DATA trust{}; trust.cbStruct=sizeof(trust); trust.dwUIChoice=WTD_UI_NONE;
    trust.fdwRevocationChecks=WTD_REVOKE_NONE; trust.dwUnionChoice=WTD_CHOICE_FILE;
    trust.pFile=&file; trust.dwStateAction=WTD_STATEACTION_VERIFY;
    trust.dwProvFlags=WTD_CACHE_ONLY_URL_RETRIEVAL;
    GUID policy=WINTRUST_ACTION_GENERIC_VERIFY_V2;
    LONG status=WinVerifyTrust(nullptr,&policy,&trust);
    trust.dwStateAction=WTD_STATEACTION_CLOSE; WinVerifyTrust(nullptr,&policy,&trust);
    using T=FileMetadata::Trust;
    out.trust=status==ERROR_SUCCESS?T::passed:status==TRUST_E_NOSIGNATURE?T::no_signature:T::failed;
    return out;
}
}
