#include "initzero/recovery.hpp"
using namespace initzero;
int main(){
    RecoveryRecord r{{L"Example",1,{65,0,0,0}},JournalStage::captured};
    if(assess_recovery(r,nullptr)!=RecoveryDecision::no_action) return 1;
    r.stage=JournalStage::intent_recorded;
    if(assess_recovery(r,nullptr)!=RecoveryDecision::conflict) return 2;
    r.stage=JournalStage::change_verified;
    if(assess_recovery(r,nullptr)!=RecoveryDecision::restore_candidate) return 3;
    if(assess_recovery(r,&r.original)!=RecoveryDecision::already_restored) return 4;
    auto changed=r.original;changed.bytes[0]=66;
    if(assess_recovery(r,&changed)!=RecoveryDecision::conflict) return 5;
    r.original.value_name.clear();
    if(assess_recovery(r,nullptr)!=RecoveryDecision::conflict) return 6;
    return 0;
}
