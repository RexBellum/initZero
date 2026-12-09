#include "initzero/production_transaction.hpp"
namespace initzero {
TransactionResult execute_production_adoption(ProductionBackend& b,AdoptionConsent& consent,RecoveryRecord& result){
    RecoveryRecord fresh;ProtectionClass protection=ProtectionClass::unknown;std::vector<ProductionHistory> history;
    if(!b.refresh||!b.verify_present||!b.verify_absent||!b.remove_if_unchanged||!b.append_verified||!b.refresh(fresh,protection,history)){
        consent.consume(fresh,ProtectionClass::unknown,{});return TransactionResult::rejected;
    }
    if(!consent.consume(fresh,protection,history))return TransactionResult::rejected;
    if(!b.verify_present(fresh))return TransactionResult::conflict;
    if(!b.append_verified(fresh,true))return TransactionResult::journal_failed;
    result=fresh;
    fresh.stage=JournalStage::intent_recorded;
    if(!b.append_verified(fresh,false))return TransactionResult::journal_failed;
    result=fresh;
    if(!b.verify_present(fresh)||!b.remove_if_unchanged(fresh))return TransactionResult::conflict;
    if(!b.verify_absent(fresh))return TransactionResult::verification_failed;
    fresh.stage=JournalStage::change_verified;
    if(!b.append_verified(fresh,false))return TransactionResult::journal_failed;
    result=fresh;return TransactionResult::completed;
}
}
