#include "initzero/windows_journal_security.hpp"
#include "initzero/windows_registry_capture.hpp"
#include <windows.h>
#include <aclapi.h>
#include <sddl.h>
namespace initzero {
namespace {
struct LocalMemory{HLOCAL p{};~LocalMemory(){if(p)LocalFree(p);}};
bool safe_path(const std::filesystem::path& path){
    if(!path.is_absolute()||path.lexically_normal()!=path||GetDriveTypeW(path.root_path().c_str())!=DRIVE_FIXED)return false;
    for(auto p=path;!p.empty();p=p.parent_path()){
        auto a=GetFileAttributesW(p.c_str());
        if(a==INVALID_FILE_ATTRIBUTES||(a&FILE_ATTRIBUTE_REPARSE_POINT))return false;
        if(p==p.root_path())break;
    }
    return true;
}
}
bool verify_private_journal_object(const std::filesystem::path& path,std::string& error){
    auto fail=[&](const char* m){error=m;return false;};
    if(!safe_path(path))return fail("Unsafe journal object path");
    std::wstring sid;if(!current_user_sid(sid,error))return false;
    PSID user=nullptr;
    if(!ConvertStringSidToSidW(sid.c_str(),&user))return fail("Cannot resolve journal owner");
    LocalMemory user_guard{user};
    BYTE system[SECURITY_MAX_SID_SIZE]{};DWORD size=sizeof(system);
    if(!CreateWellKnownSid(WinLocalSystemSid,nullptr,system,&size))return fail("Cannot resolve SYSTEM identity");
    PSECURITY_DESCRIPTOR sd=nullptr;PSID owner=nullptr;PACL acl=nullptr;
    auto rc=GetNamedSecurityInfoW(const_cast<wchar_t*>(path.c_str()),SE_FILE_OBJECT,OWNER_SECURITY_INFORMATION|DACL_SECURITY_INFORMATION,&owner,nullptr,&acl,nullptr,&sd);
    LocalMemory sd_guard{sd};
    if(rc!=ERROR_SUCCESS||!owner||!EqualSid(owner,user)||!acl)return fail("Journal owner or DACL invalid");
    bool user_access=false;
    for(DWORD i=0;i<acl->AceCount;++i){
        void* raw=nullptr;if(!GetAce(acl,i,&raw))return fail("Cannot read journal ACE");
        auto* header=static_cast<ACE_HEADER*>(raw);
        if(header->AceType!=ACCESS_ALLOWED_ACE_TYPE)return fail("Unsupported journal ACE");
        auto* ace=static_cast<ACCESS_ALLOWED_ACE*>(raw);
        auto trustee=static_cast<PSID>(&ace->SidStart);
        if(!IsValidSid(trustee)||(!EqualSid(trustee,user)&&!EqualSid(trustee,system)))return fail("Journal grants access to another principal");
        if(EqualSid(trustee,user)&&!(header->AceFlags&INHERIT_ONLY_ACE)&&(ace->Mask&FILE_ALL_ACCESS)==FILE_ALL_ACCESS)user_access=true;
    }
    if(!user_access)return fail("Journal owner lacks required access");
    error.clear();return true;
}
bool ensure_private_journal_directory(const std::filesystem::path& path,std::string& error){
    if(!path.is_absolute()||path.lexically_normal()!=path||!safe_path(path.parent_path())){error="Unsafe journal parent";return false;}
    auto attrs=GetFileAttributesW(path.c_str());
    if(attrs!=INVALID_FILE_ATTRIBUTES){
        if(!(attrs&FILE_ATTRIBUTE_DIRECTORY)){error="Journal path is not a directory";return false;}
        return verify_private_journal_object(path,error);
    }
    if(GetLastError()!=ERROR_FILE_NOT_FOUND){error="Journal directory inaccessible";return false;}
    std::wstring sid;if(!current_user_sid(sid,error))return false;
    std::wstring sddl=L"O:"+sid+L"D:P(A;OICI;FA;;;"+sid+L")(A;OICI;FA;;;SY)";
    PSECURITY_DESCRIPTOR sd=nullptr;
    if(!ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.c_str(),SDDL_REVISION_1,&sd,nullptr)){error="Cannot construct private journal ACL";return false;}
    LocalMemory guard{sd};
    SECURITY_ATTRIBUTES sa{sizeof(sa),sd,FALSE};
    if(!CreateDirectoryW(path.c_str(),&sa)){error="Cannot create private journal directory";return false;}
    return verify_private_journal_object(path,error);
}
}
