#include "initzero/windows_journal_security.hpp"
#include <windows.h>
#include <objbase.h>
#include <fstream>
#include <iostream>
#include "initzero/windows_recovery_storage.hpp"
#include "initzero/windows_registry_capture.hpp"
int main(){
    using namespace initzero;
    GUID g{};wchar_t id[40]{};
    if(FAILED(CoCreateGuid(&g))||!StringFromGUID2(g,id,40))return 1;
    auto root=std::filesystem::temp_directory_path()/(std::wstring(L"initZero-private-")+id);
    struct Cleanup{std::filesystem::path p;~Cleanup(){std::error_code e;std::filesystem::remove_all(p,e);}} cleanup{root};
    std::string error;
    if(!ensure_private_journal_directory(root,error)||!ensure_private_journal_directory(root,error)){std::cerr<<error<<'\n';return 2;}
    auto child=root/L"record.izr";
    RecoveryRecord r{{L"Synthetic",1,{65,0,0,0}}};
    if(!current_user_sid(r.owner_sid,error))return 3;
    r.scope=RecoveryScope::production_run;r.transaction_id=id;r.approval={ApprovalStatus::absent};r.executable_path=L"C:\\Synthetic.exe";r.executable_id[0]=1;r.executable_size=1;
    if(!save_recovery_record(child,r,true,error)){std::cerr<<error<<'\n';return 3;}
    if(!verify_private_journal_object(child,error)){std::cerr<<error<<'\n';return 4;}
    if(ensure_private_journal_directory(child,error)||verify_private_journal_object(root/L"missing",error))return 5;
    return 0;
}
