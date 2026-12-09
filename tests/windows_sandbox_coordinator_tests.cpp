#include "initzero/windows_sandbox_coordinator.hpp"
#include "initzero/windows_journal_catalog.hpp"
#include <windows.h>
#include <objbase.h>
int main(){
    using namespace initzero;
    GUID g{};wchar_t id[40]{};
    if(FAILED(CoCreateGuid(&g))||!StringFromGUID2(g,id,40))return 1;
    auto root=std::filesystem::temp_directory_path()/(std::wstring(L"initZero-coordinator-")+id);
    std::wstring tx;std::string error;
    struct Cleanup{std::filesystem::path p;std::wstring& id;~Cleanup(){if(!id.empty())RegDeleteKeyExW(HKEY_CURRENT_USER,(L"Software\\initZero-Test-"+id).c_str(),KEY_WOW64_64KEY,0);std::error_code ec;std::filesystem::remove_all(p,ec);}} cleanup{root,tx};
    if(!initialize_journal_root(root,error))return 2;
    if(!begin_sandbox_transaction(root,tx,error))return 3;
    std::wstring second;
    if(begin_sandbox_transaction(root,second,error)||!second.empty())return 4;
    if(restore_sandbox_transaction(root,L"..",error))return 5;
    if(!restore_sandbox_transaction(root,tx,error))return 6;
    if(restore_sandbox_transaction(root,tx,error))return 7;
    if(!scan_journal_catalog(root,error).permits_new_transaction())return 8;
    return 0;
}
