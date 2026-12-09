#include "initzero/production_transaction.hpp"
using namespace initzero;
int main(){
    RecoveryRecord snapshot{{L"Example",1,{65,0,0,0}},JournalStage::captured,L"S-1-5-21-123",64,RecoveryScope::production_run,L"{123}"};
    snapshot.approval={ApprovalStatus::absent};snapshot.executable_path=L"C:\\Example.exe";snapshot.executable_id[0]=1;snapshot.executable_size=1;
    auto p=ProtectionClass::reviewed_nonessential;
    AdoptionConsent consent;RecoveryRecord result;
    bool present=true,allow_journal=true,allow_verify=true;int removes=0;std::vector<JournalStage> stages;
    ProductionBackend b{
        [&](RecoveryRecord& r,ProtectionClass& c,std::vector<ProductionHistory>&){r=snapshot;c=p;return true;},
        [&](const RecoveryRecord&){return present;},
        [&](const RecoveryRecord&){return !present&&allow_verify;},
        [&](const RecoveryRecord&){++removes;present=false;return true;},
        [&](const RecoveryRecord& r,bool create){if(!allow_journal||create!=(r.stage==JournalStage::captured))return false;stages.push_back(r.stage);return true;}
    };
    if(execute_production_adoption(b,consent,result)!=TransactionResult::rejected||removes)return 1;
    if(!consent.approve(snapshot,p,true))return 2;
    allow_journal=false;
    if(execute_production_adoption(b,consent,result)!=TransactionResult::journal_failed||removes)return 3;
    allow_journal=true;
    if(!consent.approve(snapshot,p,true))return 4;
    allow_verify=false;
    if(execute_production_adoption(b,consent,result)!=TransactionResult::verification_failed||result.stage!=JournalStage::intent_recorded||removes!=1)return 5;
    present=true;allow_verify=true;stages.clear();
    if(!consent.approve(snapshot,p,true)||execute_production_adoption(b,consent,result)!=TransactionResult::completed)return 6;
    if(result.stage!=JournalStage::change_verified||stages!=std::vector<JournalStage>{JournalStage::captured,JournalStage::intent_recorded,JournalStage::change_verified})return 7;
    if(execute_production_adoption(b,consent,result)!=TransactionResult::rejected||removes!=2)return 8;
    return 0;
}
