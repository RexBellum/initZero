#include "initzero/windows_production_probe.hpp"
#include "initzero/windows_registry_capture.hpp"
#include "initzero/windows_approval_capture.hpp"
#include "initzero/windows_file_identity.hpp"
namespace initzero {
RestoreObservation observe_production_run(const RecoveryRecord& r){
    std::string error;std::wstring sid;
    if(r.scope!=RecoveryScope::production_run||r.registry_view!=64||r.original.value_name.empty()||r.original.type!=1||r.original.bytes.empty()||r.approval.status==ApprovalStatus::unavailable)return RestoreObservation::unavailable;
    if(!current_user_sid(sid,error)||sid!=r.owner_sid)return RestoreObservation::unavailable;
    FileIdentity observed;
    if(!query_file_identity(r.executable_path,observed,error))return RestoreObservation::unavailable;
    if(observed.file_id!=r.executable_id||observed.volume!=r.volume_id||observed.size!=r.executable_size||observed.last_write!=r.executable_last_write)return RestoreObservation::conflict;
    RegistrySnapshot original;
    auto status=capture_user_run(r.original.value_name,original,error);
    if(status==CaptureStatus::unavailable)return RestoreObservation::unavailable;
    auto approval=capture_user_run_approval(r.original.value_name);
    if(approval.status==ApprovalStatus::unavailable)return RestoreObservation::unavailable;
    if(approval!=r.approval)return RestoreObservation::conflict;
    if(status==CaptureStatus::absent)return RestoreObservation::absent;
    return original==r.original?RestoreObservation::original_present:RestoreObservation::conflict;
}
}
