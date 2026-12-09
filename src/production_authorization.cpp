#include "initzero/production_authorization.hpp"
#include "initzero/recovery_codec.hpp"
#include <sstream>
namespace initzero {
namespace {
bool valid_snapshot(const RecoveryRecord& r){
    if(r.scope!=RecoveryScope::production_run||r.stage!=JournalStage::captured)return false;
    std::ostringstream out;std::string error;
    return write_recovery(out,r,error);
}
bool identical(const RecoveryRecord& a,const RecoveryRecord& b){
    return a.original==b.original&&a.stage==b.stage&&a.owner_sid==b.owner_sid&&a.registry_view==b.registry_view&&a.scope==b.scope&&a.transaction_id==b.transaction_id&&a.approval==b.approval&&a.executable_path==b.executable_path&&a.executable_id==b.executable_id&&a.volume_id==b.volume_id&&a.executable_size==b.executable_size&&a.executable_last_write==b.executable_last_write;
}
ProductionDecision decision(const RecoveryRecord& r,ProtectionClass p,std::span<const ProductionHistory> h){
    RecoveryRecord backup;backup.original=r.original;backup.owner_sid=r.owner_sid;backup.registry_view=r.registry_view;backup.scope=RecoveryScope::user_run_backup;backup.approval=r.approval;
    return evaluate_production_plan(backup,p,h);
}
}
bool AdoptionConsent::approve(const RecoveryRecord& snapshot,ProtectionClass protection,bool explicit_confirmation){
    approved_.reset();
    if(!explicit_confirmation||!valid_snapshot(snapshot)||decision(snapshot,protection,{})!=ProductionDecision::review_required)return false;
    approved_=snapshot;return true;
}
bool AdoptionConsent::consume(const RecoveryRecord& fresh,ProtectionClass protection,std::span<const ProductionHistory> history){
    auto approved=std::move(approved_);approved_.reset();
    if(!approved||!valid_snapshot(fresh)||!identical(*approved,fresh))return false;
    return decision(fresh,protection,history)==ProductionDecision::review_required;
}
}
