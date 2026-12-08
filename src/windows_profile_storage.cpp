#include "initzero/windows_profile_storage.hpp"
#include <windows.h>
#include <objbase.h>
#include <sstream>
namespace initzero {
namespace {
bool save_bytes(const std::filesystem::path& path,const std::string& bytes,bool create_only,std::string& error) {
    auto fail=[&](const char* msg,DWORD code){error=std::string(msg)+" ("+std::to_string(code)+")";return false;};
    std::error_code ec;
    auto target=std::filesystem::absolute(path,ec);
    if(ec){error="Cannot resolve configuration path";return false;}
    if(GetDriveTypeW(target.root_path().c_str())!=DRIVE_FIXED){error="Configuration must be on a local fixed drive";return false;}
    DWORD attrs=GetFileAttributesW(target.c_str());
    if(attrs!=INVALID_FILE_ATTRIBUTES && (attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))) {error="Unsafe configuration target";return false;}
    GUID id{};if(FAILED(CoCreateGuid(&id))){error="Cannot allocate temporary filename";return false;}
    wchar_t guid[40]{};if(!StringFromGUID2(id,guid,40)){error="Cannot format temporary filename";return false;}
    auto temp=target.parent_path()/(std::wstring(L".initzero-")+guid+L".tmp");
    HANDLE h=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE) return fail("Cannot create temporary configuration",GetLastError());
    DWORD written=0;
    bool ok=WriteFile(h,bytes.data(),static_cast<DWORD>(bytes.size()),&written,nullptr)&&written==bytes.size()&&FlushFileBuffers(h);
    DWORD code=ok?ERROR_SUCCESS:GetLastError();
    if(!CloseHandle(h)&&ok){ok=false;code=GetLastError();}
    if(!ok){DeleteFileW(temp.c_str());return fail("Cannot write configuration",code);}
    // Same-directory rename; do not fall back to a cross-volume copy.
    DWORD flags=MOVEFILE_WRITE_THROUGH|(create_only?0:MOVEFILE_REPLACE_EXISTING);
    if(!MoveFileExW(temp.c_str(),target.c_str(),flags)){code=GetLastError();DeleteFileW(temp.c_str());return fail("Cannot publish configuration",code);}
    error.clear();return true;
}
}
bool save_profile_file(const std::filesystem::path& path,const ProfileStore& store,bool create_only,std::string& error){
    std::ostringstream stream;if(!write_profiles(stream,store,error))return false;
    auto bytes=stream.str();ProfileStore verified;std::istringstream check(bytes);
    if(!read_profiles(check,verified,error))return false;
    return save_bytes(path,bytes,create_only,error);
}
bool save_binding_file(const std::filesystem::path& path,const ProfileStore& store,const Bindings& bindings,bool create_only,std::string& error){
    std::wostringstream stream;if(!write_bindings(stream,store,bindings,error))return false;
    auto wide=stream.str();
    int size=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,wide.data(),static_cast<int>(wide.size()),nullptr,0,nullptr,nullptr);
    if(size<=0){error="Invalid Unicode binding data";return false;}
    std::string bytes(size,'\0');
    if(WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,wide.data(),static_cast<int>(wide.size()),bytes.data(),size,nullptr,nullptr)!=size){error="Encoding failed";return false;}
    return save_bytes(path,bytes,create_only,error);
}
}
