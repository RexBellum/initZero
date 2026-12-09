#include "initzero/production_restore.hpp"
#include "initzero/recovery_codec.hpp"
#include <sstream>
namespace initzero {
TransactionResult execute_production_restore(ProductionRestoreBackend& b,bool confirmed,RecoveryRecord& result){
    if(!confirmed||!b.reload_verified||!b.observe||!b.restore_if_absent||!b.append_verified)return TransactionResult::rejected;
    RecoveryRecord r;
    if(!b.reload_verified(r)||r.scope!=RecoveryScope::production_run||r.stage!=JournalStage::change_verified)return TransactionResult::rejected;
    std::ostringstream encoded;std::string error;
    if(!write_recovery(encoded,r,error))return TransactionResult::rejected;
    result=r;
    auto observed=b.observe(r);
    if(observed!=RestoreObservation::absent&&observed!=RestoreObservation::original_present)return TransactionResult::conflict;
    if(observed==RestoreObservation::absent&&!b.restore_if_absent(r))return TransactionResult::conflict;
    if(b.observe(r)!=RestoreObservation::original_present)return TransactionResult::verification_failed;
    r.stage=JournalStage::restored;
    if(!b.append_verified(r))return TransactionResult::journal_failed;
    result=r;return TransactionResult::completed;
}
}
