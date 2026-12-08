#include "initzero/recovery.hpp"
namespace initzero {
RecoveryDecision assess_recovery(const RecoveryRecord& record,const RegistrySnapshot* observed){
    if(record.original.value_name.empty() || record.original.bytes.empty() ||
       (record.original.type!=1 && record.original.type!=2)) return RecoveryDecision::conflict;
    if(record.stage==JournalStage::captured) return RecoveryDecision::no_action;
    if(observed && *observed==record.original) return RecoveryDecision::already_restored;
    if(observed) return RecoveryDecision::conflict;
    // Absence after intent alone is ambiguous: do not overwrite or recreate automatically.
    if(record.stage==JournalStage::change_verified) return RecoveryDecision::restore_candidate;
    return RecoveryDecision::conflict;
}
}
