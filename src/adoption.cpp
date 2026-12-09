#include "initzero/adoption.hpp"
namespace initzero {
namespace {
bool valid(const RecoveryRecord& r){
    return r.scope==RecoveryScope::sandbox&&!r.transaction_id.empty()&&!r.owner_sid.empty()&&r.registry_view==64&&!r.original.value_name.empty()&&!r.original.bytes.empty()&&(r.original.type==1||r.original.type==2);
}
bool advance(AdoptionBackend& b,RecoveryRecord& r,JournalStage stage,bool create=false){
    auto next=r;next.stage=stage;
    if(!b.persist_verified(next,create))return false;
    r=std::move(next);return true;
}
}
TransactionResult adopt(AdoptionBackend& b,RecoveryRecord& r){
    if(!valid(r)||!b.matches_identity||!b.matches_identity(r)||r.stage!=JournalStage::captured)return TransactionResult::rejected;
    RegistrySnapshot current;
    if(b.observe(current)!=Observation::present||current!=r.original)return TransactionResult::conflict;
    if(!advance(b,r,JournalStage::captured,true)||!advance(b,r,JournalStage::intent_recorded))return TransactionResult::journal_failed;
    if(!b.remove_if_matching(r.original))return TransactionResult::conflict;
    if(b.observe(current)!=Observation::absent)return TransactionResult::verification_failed;
    if(!advance(b,r,JournalStage::change_verified))return TransactionResult::journal_failed;
    return TransactionResult::completed;
}
TransactionResult restore(AdoptionBackend& b,RecoveryRecord& r){
    if(!valid(r)||!b.matches_identity||!b.matches_identity(r)||r.stage!=JournalStage::change_verified)return TransactionResult::rejected;
    RegistrySnapshot current;auto state=b.observe(current);
    if(state==Observation::unavailable||(state==Observation::present&&current!=r.original))return TransactionResult::conflict;
    if(state==Observation::absent&&!b.restore_if_absent(r.original))return TransactionResult::conflict;
    if(b.observe(current)!=Observation::present||current!=r.original)return TransactionResult::verification_failed;
    if(!advance(b,r,JournalStage::restored))return TransactionResult::journal_failed;
    return TransactionResult::completed;
}
Reconciliation reconcile(AdoptionBackend& b,const RecoveryRecord& r){
    if(!valid(r)||!b.matches_identity||!b.matches_identity(r))return Reconciliation::rejected;
    RegistrySnapshot current;auto state=b.observe(current);
    if(state==Observation::unavailable||(state==Observation::present&&current!=r.original))return Reconciliation::conflict;
    if(r.stage==JournalStage::intent_recorded&&state==Observation::absent)return Reconciliation::ambiguous;
    if(r.stage==JournalStage::change_verified&&state==Observation::absent)return Reconciliation::removed_verified;
    if(r.stage==JournalStage::restored&&state==Observation::present)return Reconciliation::restored_verified;
    if((r.stage==JournalStage::captured||r.stage==JournalStage::intent_recorded)&&state==Observation::present)return Reconciliation::unchanged;
    return Reconciliation::ambiguous;
}
}
