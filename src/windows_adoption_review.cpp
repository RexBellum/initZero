#include "initzero/windows_adoption_review.hpp"
#include "initzero/windows_registry_capture.hpp"
#include "initzero/windows_approval_capture.hpp"
#include <windows.h>
#include <cstring>
namespace initzero {
EligibilityResult review_user_run(const StartupInventory& inventory,const std::wstring& name,const std::wstring& expected_path,const FileIdentity& expected_identity,bool protected_app){
    auto blocked=[](const wchar_t* reason){return EligibilityResult{Eligibility::blocked,reason};};
    if(!inventory.warnings.empty())return blocked(L"Incomplete startup inventory");
    const StartupEntry* entry=nullptr;
    for(auto const& e:inventory.entries){
        if(e.source==L"HKCU Run"&&CompareStringOrdinal(e.name.c_str(),-1,name.c_str(),-1,TRUE)==CSTR_EQUAL){
            if(entry)return blocked(L"Ambiguous entry");entry=&e;
        }
    }
    if(!entry||entry->executable.empty()||expected_path.empty()||CompareStringOrdinal(entry->executable.c_str(),-1,expected_path.c_str(),-1,TRUE)!=CSTR_EQUAL)return blocked(L"Executable path mismatch");
    RegistrySnapshot snapshot;std::string error;
    if(capture_user_run(name,snapshot,error)!=CaptureStatus::found||snapshot.type!=REG_SZ||snapshot.bytes.size()%sizeof(wchar_t))return blocked(L"Unsupported or unavailable command");
    std::wstring command(snapshot.bytes.size()/sizeof(wchar_t),L'\0');
    std::memcpy(command.data(),snapshot.bytes.data(),snapshot.bytes.size());
    if(command.empty()||command.back()!=L'\0')return blocked(L"Malformed command");
    command.pop_back();
    if(command.find(L'\0')!=std::wstring::npos||CompareStringOrdinal(executable_candidate(command).c_str(),-1,expected_path.c_str(),-1,TRUE)!=CSTR_EQUAL)return blocked(L"Current command no longer matches");
    FileIdentity observed;
    if(!query_file_identity(expected_path,observed,error)||observed!=expected_identity)return blocked(L"Executable identity changed or unavailable");
    auto approval=capture_user_run_approval(name);
    return assess_eligibility(*entry,approval,protected_app,true);
}
}
