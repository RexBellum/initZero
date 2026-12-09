#include "initzero/production_restore.hpp"
using namespace initzero;
int main(){
    RecoveryRecord r{{L"Example",1,{65,0,0,0}},JournalStage::change_verified,L"S-1-5-21-123",64,RecoveryScope::production_run,L"{123}"};
    r.approval={ApprovalStatus::absent};r.executable_path=L"C:\\Example.exe";r.executable_id[0]=1;r.executable_size=1;
    RecoveryRecord result;auto observed=RestoreObservation::absent;int writes=0;bool journal_ok=false;
    ProductionRestoreBackend b{
        [&](RecoveryRecord& out){out=r;return true;},
        [&](const RecoveryRecord&){return observed;},
        [&](const RecoveryRecord&){++writes;observed=RestoreObservation::original_present;return true;},
        [&](const RecoveryRecord& next){if(!journal_ok)return false;r=next;return true;}
    };
    if(execute_production_restore(b,false,result)!=TransactionResult::rejected||writes)return 1;
    observed=RestoreObservation::conflict;
    if(execute_production_restore(b,true,result)!=TransactionResult::conflict||writes)return 2;
    observed=RestoreObservation::absent;
    if(execute_production_restore(b,true,result)!=TransactionResult::journal_failed||writes!=1||result.stage!=JournalStage::change_verified)return 3;
    journal_ok=true;
    if(execute_production_restore(b,true,result)!=TransactionResult::completed||writes!=1||result.stage!=JournalStage::restored)return 4;
    if(execute_production_restore(b,true,result)!=TransactionResult::rejected||writes!=1)return 5;
    r.stage=JournalStage::change_verified;r.scope=RecoveryScope::sandbox;
    if(execute_production_restore(b,true,result)!=TransactionResult::rejected)return 6;
    return 0;
}
