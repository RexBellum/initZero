#include "initzero/managed_catalog.hpp"
using namespace initzero;
int main(){
    RecoveryRecord r{{L"InertTest",1,{65,0,0,0}},JournalStage::change_verified,L"S-1-5-21-123",64,RecoveryScope::sandbox,L"{123}"};
    std::vector<RecoveryRecord> records{r};
    auto c=project_managed_catalog(records);
    if(!c.valid||c.active.size()!=1||c.active[0].transaction_id!=r.transaction_id)return 1;
    records.push_back(r);if(project_managed_catalog(records).valid)return 2;
    records.pop_back();records[0].stage=JournalStage::restored;
    c=project_managed_catalog(records);if(!c.valid||!c.active.empty())return 3;
    records[0].stage=JournalStage::intent_recorded;if(project_managed_catalog(records).valid)return 4;
    records[0].stage=JournalStage::change_verified;records[0].scope=RecoveryScope::user_run_backup;
    if(project_managed_catalog(records).valid)return 5;
    auto p=r;p.scope=RecoveryScope::production_run;p.approval={ApprovalStatus::absent};p.executable_path=L"C:\\Example.exe";p.executable_id[0]=1;p.executable_size=1;
    records={p};if(!project_managed_catalog(records,RecoveryScope::production_run).valid||project_managed_catalog(records).valid)return 6;
    auto q=p;q.transaction_id=L"{456}";q.original.value_name=L"Other";
    records.push_back(q);if(project_managed_catalog(records,RecoveryScope::production_run).active.size()!=2)return 7;
    records.back().original.value_name=L"INERTTEST";
    if(project_managed_catalog(records,RecoveryScope::production_run).valid)return 8;
    return 0;
}
