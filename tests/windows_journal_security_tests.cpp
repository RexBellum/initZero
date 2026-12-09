#include "initzero/windows_journal_security.hpp"
#include <windows.h>
#include <objbase.h>
#include <fstream>
int main(){
    using namespace initzero;
    GUID g{};wchar_t id[40]{};
    if(FAILED(CoCreateGuid(&g))||!StringFromGUID2(g,id,40))return 1;
    auto root=std::filesystem::temp_directory_path()/(std::wstring(L"initZero-private-")+id);
    struct Cleanup{std::filesystem::path p;~Cleanup(){std::error_code e;std::filesystem::remove_all(p,e);}} cleanup{root};
    std::string error;
    if(!ensure_private_journal_directory(root,error)||!ensure_private_journal_directory(root,error))return 2;
    auto child=root/L"record.izr";
    {std::ofstream f(child);f<<"synthetic";if(!f)return 3;}
    if(!verify_private_journal_object(child,error))return 4;
    if(ensure_private_journal_directory(child,error)||verify_private_journal_object(root/L"missing",error))return 5;
    return 0;
}
