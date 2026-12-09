#include "initzero/windows_production_probe.hpp"
#include "initzero/windows_registry_capture.hpp"
#include "initzero/windows_approval_capture.hpp"
#include "initzero/windows_file_identity.hpp"
#include <windows.h>
#include <objbase.h>
int main(){
    using namespace initzero;
    RecoveryRecord r;
    if(observe_production_run(r)!=RestoreObservation::unavailable)return 1;
    wchar_t self[32768]{};
    auto n=GetModuleFileNameW(nullptr,self,32768);
    if(!n||n>=32768)return 2;
    FileIdentity id;std::string error;
    if(!query_file_identity(self,id,error)||!current_user_sid(r.owner_sid,error))return 3;
    GUID g{};wchar_t name[40]{};
    if(FAILED(CoCreateGuid(&g))||!StringFromGUID2(g,name,40))return 4;
    r.scope=RecoveryScope::production_run;r.original={name,1,{65,0,0,0}};r.executable_path=self;r.executable_id=id.file_id;r.volume_id=id.volume;r.executable_size=id.size;r.executable_last_write=id.last_write;
    r.approval=capture_user_run_approval(name);
    if(r.approval.status!=ApprovalStatus::absent)return 5;
    if(observe_production_run(r)!=RestoreObservation::absent)return 6;
    ++r.executable_size;
    if(observe_production_run(r)!=RestoreObservation::conflict)return 7;
    return 0;
}
