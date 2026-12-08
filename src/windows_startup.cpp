#include "initzero/windows_startup.hpp"
#include <windows.h>
#include <memory>
namespace initzero {
namespace {
struct KeyCloser { void operator()(HKEY h) const { if(h) RegCloseKey(h); } };
void scan(HKEY hive, REGSAM view, const wchar_t* label, StartupInventory& out) {
    HKEY raw{};
    auto rc = RegOpenKeyExW(hive, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_QUERY_VALUE | view, &raw);
    if (rc == ERROR_FILE_NOT_FOUND) return;
    if (rc != ERROR_SUCCESS) { out.warnings.emplace_back(std::wstring(label)+L": open error "+std::to_wstring(rc)); return; }
    std::unique_ptr<std::remove_pointer_t<HKEY>, KeyCloser> key(raw);
    for (DWORD i=0;;++i) {
        wchar_t name[16384]; DWORD len=16384, type=0;
        rc=RegEnumValueW(key.get(), i, name, &len, nullptr, &type, nullptr, nullptr);
        if (rc==ERROR_NO_MORE_ITEMS) break;
        if (rc!=ERROR_SUCCESS) { out.warnings.emplace_back(std::wstring(label)+L": enumeration error "+std::to_wstring(rc)); break; }
        if(type==REG_SZ || type==REG_EXPAND_SZ) out.entries.push_back({label,std::wstring(name,len)});
    }
}
}
StartupInventory scan_run_keys() {
    StartupInventory out;
    scan(HKEY_CURRENT_USER, 0, L"HKCU Run", out);
    scan(HKEY_LOCAL_MACHINE, KEY_WOW64_64KEY, L"HKLM Run (64-bit)", out);
    scan(HKEY_LOCAL_MACHINE, KEY_WOW64_32KEY, L"HKLM Run (32-bit)", out);
    return out;
}
}
