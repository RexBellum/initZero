#include "initzero/windows_startup.hpp"
#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <memory>
#include <type_traits>
#include <filesystem>
namespace initzero {
namespace {
struct KeyCloser { void operator()(HKEY h) const { if(h) RegCloseKey(h); } };
using Key=std::unique_ptr<std::remove_pointer_t<HKEY>,KeyCloser>;
void warn(StartupInventory& out,const std::wstring& label,LONG code) {
    out.warnings.push_back(label+L": error "+std::to_wstring(code));
}
// StartupApproved is undocumented: report observed markers as hints, never authority.
void read_approval(HKEY hive,const wchar_t* bucket,StartupEntry& entry) {
    std::wstring path=L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\";
    path+=bucket;
    HKEY raw{};
    if(RegOpenKeyExW(hive,path.c_str(),0,KEY_QUERY_VALUE|KEY_WOW64_64KEY,&raw)!=ERROR_SUCCESS) return;
    Key key(raw);
    BYTE data[12]{}; DWORD size=sizeof(data),type=0;
    if(RegQueryValueExW(key.get(),entry.name.c_str(),nullptr,&type,data,&size)!=ERROR_SUCCESS || type!=REG_BINARY || size!=sizeof(data)) return;
    if(data[1] || data[2] || data[3]) return;
    if(data[0]==2) { entry.state=EntryState::enabled; entry.state_evidence=L"StartupApproved marker 02 (heuristic)"; }
    else if(data[0]==3) { entry.state=EntryState::disabled; entry.state_evidence=L"StartupApproved marker 03 (heuristic)"; }
}
std::wstring expand(const std::wstring& input) {
    DWORD size=ExpandEnvironmentStringsW(input.c_str(),nullptr,0);
    if(!size || size>32768) return {};
    std::wstring result(size,L'\0');
    DWORD used=ExpandEnvironmentStringsW(input.c_str(),result.data(),size);
    if(!used || used>size) return {};
    result.resize(used-1); return result;
}
void scan_key(HKEY hive, REGSAM view, const wchar_t* key_name, const wchar_t* label, EntryKind kind, StartupInventory& out) {
    HKEY raw{};
    std::wstring key_path=L"Software\\Microsoft\\Windows\\CurrentVersion\\"; key_path+=key_name;
    auto rc=RegOpenKeyExW(hive,key_path.c_str(),0,KEY_QUERY_VALUE|view,&raw);
    if(rc==ERROR_FILE_NOT_FOUND) return;
    if(rc!=ERROR_SUCCESS) { warn(out,label,rc); return; }
    Key key(raw);
    for(DWORD i=0;;++i) {
        wchar_t name[16384]; DWORD len=16384,type=0,bytes=0;
        rc=RegEnumValueW(key.get(),i,name,&len,nullptr,&type,nullptr,&bytes);
        if(rc==ERROR_NO_MORE_ITEMS) break;
        if(rc!=ERROR_SUCCESS) { warn(out,label,rc); break; }
        if(type!=REG_SZ && type!=REG_EXPAND_SZ) continue;
        StartupEntry entry{label,std::wstring(name,len),{},kind};
        if(bytes<=65536 && bytes%sizeof(wchar_t)==0) {
            std::wstring command(bytes/sizeof(wchar_t)+1,L'\0');
            DWORD actual=bytes,actual_type=0;
            rc=RegQueryValueExW(key.get(),name,nullptr,&actual_type,reinterpret_cast<BYTE*>(command.data()),&actual);
            if(rc==ERROR_SUCCESS && actual_type==type && actual%sizeof(wchar_t)==0) {
                command.resize(actual/sizeof(wchar_t));
                while(!command.empty() && command.back()==L'\0') command.pop_back();
                if(command.find(L'\0')==std::wstring::npos)
                    entry.executable=executable_candidate(type==REG_EXPAND_SZ?expand(command):command);
            } else warn(out,label,rc);
        }
        if(kind==EntryKind::run) read_approval(hive,view==KEY_WOW64_32KEY?L"Run32":L"Run",entry);
        out.entries.push_back(std::move(entry));
    }
}
std::wstring shortcut_target(const std::filesystem::path& path) {
    IShellLinkW* link=nullptr;
    if(FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link)))) return {};
    IPersistFile* file=nullptr; std::wstring result;
    if(SUCCEEDED(link->QueryInterface(IID_PPV_ARGS(&file)))) {
        if(SUCCEEDED(file->Load(path.c_str(),STGM_READ))) {
            wchar_t target[32768]{};
            if(SUCCEEDED(link->GetPath(target,32768,nullptr,SLGP_RAWPATH)))
                result=executable_candidate(L"\""+expand(target)+L"\"");
        }
        file->Release();
    }
    link->Release(); return result;
}
void scan_folder(REFKNOWNFOLDERID id,const wchar_t* label,StartupInventory& out,bool com_ready) {
    PWSTR raw=nullptr;
    auto hr=SHGetKnownFolderPath(id,0,nullptr,&raw);
    if(FAILED(hr)) { warn(out,label,hr); return; }
    std::filesystem::path folder(raw); CoTaskMemFree(raw);
    std::error_code ec;
    for(std::filesystem::directory_iterator it(folder,ec),end;!ec && it!=end;it.increment(ec)) {
        auto path=it->path();
        std::error_code file_error;
        if(!it->is_regular_file(file_error)) { if(file_error) warn(out,label,file_error.value()); continue; }
        if(_wcsicmp(path.filename().c_str(),L"desktop.ini")==0) continue;
        StartupEntry entry{label,path.filename().wstring(),{},EntryKind::startup_file};
        if(_wcsicmp(path.extension().c_str(),L".exe")==0) entry.executable=path.wstring();
        else if(com_ready && _wcsicmp(path.extension().c_str(),L".lnk")==0) entry.executable=shortcut_target(path);
        read_approval(IsEqualGUID(id,FOLDERID_Startup)?HKEY_CURRENT_USER:HKEY_LOCAL_MACHINE,L"StartupFolder",entry);
        out.entries.push_back(std::move(entry));
    }
    if(ec) warn(out,label,ec.value());
}
}
StartupInventory scan_startup() {
    StartupInventory out;
    for(auto once:{false,true}) {
        auto kind=once?EntryKind::run_once:EntryKind::run;
        auto key=once?L"RunOnce":L"Run";
        scan_key(HKEY_CURRENT_USER,0,key,once?L"HKCU RunOnce":L"HKCU Run",kind,out);
        scan_key(HKEY_LOCAL_MACHINE,KEY_WOW64_64KEY,key,once?L"HKLM RunOnce (64-bit)":L"HKLM Run (64-bit)",kind,out);
        scan_key(HKEY_LOCAL_MACHINE,KEY_WOW64_32KEY,key,once?L"HKLM RunOnce (32-bit)":L"HKLM Run (32-bit)",kind,out);
    }
    auto hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    bool ready=SUCCEEDED(hr);
    scan_folder(FOLDERID_Startup,L"User Startup",out,ready);
    scan_folder(FOLDERID_CommonStartup,L"Common Startup",out,ready);
    if(ready) { scan_tasks(out); CoUninitialize(); }
    else warn(out,L"COM initialization",hr);
    flag_possible_duplicates(out);
    return out;
}
}
