#include "initzero/windows_processes.hpp"
#include <windows.h>
#include <tlhelp32.h>
#include <algorithm>
namespace initzero {
namespace {
struct Handle {
    HANDLE value;
    ~Handle(){ if(value && value!=INVALID_HANDLE_VALUE) CloseHandle(value); }
    Handle(const Handle&)=delete;
    Handle& operator=(const Handle&)=delete;
    explicit Handle(HANDLE h):value(h){}
};
bool same_path(const std::wstring& a,const std::wstring& b) {
    auto x=a,y=b;
    std::replace(x.begin(),x.end(),L'/',L'\\');
    std::replace(y.begin(),y.end(),L'/',L'\\');
    return CompareStringOrdinal(x.c_str(),-1,y.c_str(),-1,TRUE)==CSTR_EQUAL;
}
}
void correlate_current_session(StartupInventory& inventory) {
    DWORD current_session=0;
    if(!ProcessIdToSessionId(GetCurrentProcessId(),&current_session)) {
        inventory.warnings.push_back(L"Cannot determine current process session"); return;
    }
    Handle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0));
    if(snapshot.value==INVALID_HANDLE_VALUE) { inventory.warnings.push_back(L"Process snapshot unavailable"); return; }
    PROCESSENTRY32W process{}; process.dwSize=sizeof(process);
    if(!Process32FirstW(snapshot.value,&process)) { inventory.warnings.push_back(L"Process enumeration unavailable"); return; }
    unsigned skipped=0;
    do {
        DWORD session=0;
        if(!ProcessIdToSessionId(process.th32ProcessID,&session) || session!=current_session) continue;
        Handle handle(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,process.th32ProcessID));
        if(!handle.value) { ++skipped; continue; }
        std::wstring image(32768,L'\0'); DWORD size=static_cast<DWORD>(image.size());
        if(!QueryFullProcessImageNameW(handle.value,0,image.data(),&size)) { ++skipped; continue; }
        image.resize(size);
        for(auto& entry:inventory.entries)
            if(!entry.executable.empty() && same_path(entry.executable,image)) entry.matching_pids.push_back(process.th32ProcessID);
    } while(Process32NextW(snapshot.value,&process));
    if(GetLastError()!=ERROR_NO_MORE_FILES) inventory.warnings.push_back(L"Process enumeration incomplete");
    if(skipped) inventory.warnings.push_back(L"Current-session process paths unavailable: "+std::to_wstring(skipped));
}
}
