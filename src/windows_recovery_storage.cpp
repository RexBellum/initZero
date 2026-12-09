#include "initzero/windows_recovery_storage.hpp"
#include "initzero/recovery_codec.hpp"
#include "initzero/windows_journal_security.hpp"
#include "initzero/windows_registry_capture.hpp"
#include <windows.h>
#include <sddl.h>
#include <dpapi.h>
#include <objbase.h>
#include <sstream>
#include <fstream>
#include <memory>
namespace initzero {
namespace {
constexpr DWORD max_blob=1024*1024;
struct LocalFreeBytes {void operator()(BYTE* p)const noexcept{if(p)LocalFree(p);}};
bool local_path(const std::filesystem::path& path,std::string& error){
    if(!path.is_absolute()||path.extension()!=L".izr"||GetDriveTypeW(path.root_path().c_str())!=DRIVE_FIXED){error="Use an absolute .izr path on a local fixed drive";return false;}
    auto attrs=GetFileAttributesW(path.c_str());
    if(attrs!=INVALID_FILE_ATTRIBUTES&&(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))){error="Unsafe recovery file";return false;}
    return true;
}
}
bool save_recovery_record(const std::filesystem::path& path,const RecoveryRecord& record,bool create_only,std::string& error){
    if(!local_path(path,error))return false;
    std::ostringstream stream(std::ios::binary);if(!write_recovery(stream,record,error))return false;
    auto plain=stream.str();
    DATA_BLOB input{static_cast<DWORD>(plain.size()),reinterpret_cast<BYTE*>(plain.data())},output{};
    BOOL encrypted=CryptProtectData(&input,L"initZero recovery v1",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&output);
    SecureZeroMemory(plain.data(),plain.size());
    if(!encrypted){error="Recovery encryption failed";return false;}
    std::unique_ptr<BYTE,LocalFreeBytes> owned(output.pbData);
    if(!output.cbData||output.cbData>max_blob){error="Encrypted record exceeds limit";return false;}
    GUID id{};wchar_t guid[40]{};
    if(FAILED(CoCreateGuid(&id))||!StringFromGUID2(id,guid,40)){error="Temporary name failed";return false;}
    auto temp=path.parent_path()/(std::wstring(L".initzero-recovery-")+guid+L".tmp");
    PSECURITY_DESCRIPTOR sd=nullptr;
    struct SecurityGuard{PSECURITY_DESCRIPTOR& p;~SecurityGuard(){if(p)LocalFree(p);}} security_guard{sd};
    SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,FALSE};
    if(record.scope==RecoveryScope::production_run){
        std::wstring sid;
        if(!current_user_sid(sid,error)||sid!=record.owner_sid||!verify_private_journal_object(path.parent_path(),error))return false;
        auto sddl=L"O:"+sid+L"D:P(A;;FA;;;"+sid+L")(A;;FA;;;SY)";
        if(!ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.c_str(),SDDL_REVISION_1,&sd,nullptr)){error="Cannot construct recovery file ACL";return false;}
        sa.lpSecurityDescriptor=sd;
    }
    HANDLE h=CreateFileW(temp.c_str(),GENERIC_WRITE,0,sd?&sa:nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE){error="Cannot create temporary recovery file";return false;}
    DWORD written=0;bool ok=WriteFile(h,output.pbData,output.cbData,&written,nullptr)&&written==output.cbData&&FlushFileBuffers(h);
    if(!CloseHandle(h))ok=false;
    if(ok&&record.scope==RecoveryScope::production_run)ok=verify_private_journal_object(temp,error);
    if(ok)ok=MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH|(create_only?0:MOVEFILE_REPLACE_EXISTING))!=FALSE;
    if(!ok){DeleteFileW(temp.c_str());error="Recovery file publish failed";return false;}
    error.clear();return true;
}
bool load_recovery_record(const std::filesystem::path& path,RecoveryRecord& record,std::string& error){
    if(!local_path(path,error))return false;
    std::ifstream in(path,std::ios::binary|std::ios::ate);
    auto size=in.tellg();
    if(!in||size<=0||size>max_blob){error="Invalid recovery file size";return false;}
    std::vector<BYTE> data(static_cast<size_t>(size));in.seekg(0);
    if(!in.read(reinterpret_cast<char*>(data.data()),static_cast<std::streamsize>(data.size()))){error="Recovery read failed";return false;}
    DATA_BLOB input{static_cast<DWORD>(data.size()),data.data()},output{};
    if(!CryptUnprotectData(&input,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&output)){error="Recovery authentication or decryption failed";return false;}
    std::unique_ptr<BYTE,LocalFreeBytes> owned(output.pbData);
    if(!output.cbData||output.cbData>max_blob){if(output.pbData)SecureZeroMemory(output.pbData,output.cbData);error="Invalid decrypted record size";return false;}
    std::string plain(reinterpret_cast<char*>(output.pbData),output.cbData);
    SecureZeroMemory(output.pbData,output.cbData);
    std::istringstream decoded(plain,std::ios::binary);
    bool ok=read_recovery(decoded,record,error);
    SecureZeroMemory(plain.data(),plain.size());
    return ok;
}
}
