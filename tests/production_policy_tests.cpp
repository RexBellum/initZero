#include "initzero/production_policy.hpp"
using namespace initzero;
int main(){
    RecoveryRecord r{{L"Example",1,{65,0,0,0}},JournalStage::captured,L"S-1-5-21-123",64,RecoveryScope::user_run_backup};
    r.approval={ApprovalStatus::absent};
    std::vector<ProductionHistory> h;
    auto check=[&]{return evaluate_production_plan(r,ProtectionClass::reviewed_nonessential,h);};
    if(check()!=ProductionDecision::review_required)return 1;
    if(evaluate_production_plan(r,ProtectionClass::unknown,h)!=ProductionDecision::protected_or_unknown)return 2;
    h.push_back({{r.owner_sid,L"Other",64},L"id1",JournalStage::change_verified});
    if(check()!=ProductionDecision::review_required)return 3;
    h.push_back({{r.owner_sid,L"EXAMPLE",64},L"id2",JournalStage::change_verified});
    if(check()!=ProductionDecision::duplicate_source)return 4;
    h.back().stage=JournalStage::restored;
    if(check()!=ProductionDecision::review_required)return 5;
    h.front().stage=JournalStage::intent_recorded;
    if(check()!=ProductionDecision::unresolved_history)return 6;
    h.clear();r.approval={};
    if(check()!=ProductionDecision::invalid_record)return 7;
    r.approval={ApprovalStatus::absent};r.scope=RecoveryScope::sandbox;
    if(check()!=ProductionDecision::invalid_record)return 8;
    return 0;
}
