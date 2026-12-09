#include "initzero/adoption.hpp"
#include <optional>
using namespace initzero;
int main(){
    RecoveryRecord r{{L"test",1,{65,0,0,0}},JournalStage::captured,L"S-1-5-21-123",64};
    auto original=r;
    std::optional<RegistrySnapshot> value=r.original;
    std::optional<RecoveryRecord> disk;
    bool fail_journal=false;int mutations=0;
    AdoptionBackend b{
        [&](RegistrySnapshot& out){if(!value)return Observation::absent;out=*value;return Observation::present;},
        [&](const RegistrySnapshot& expected){if(!value||*value!=expected||!disk||disk->stage!=JournalStage::intent_recorded)return false;value.reset();++mutations;return true;},
        [&](const RegistrySnapshot& expected){if(value)return false;value=expected;++mutations;return true;},
        [&](const RecoveryRecord& record,bool create){if(fail_journal||(create&&disk))return false;disk=record;return true;}
    };
    fail_journal=true;
    if(adopt(b,r)!=TransactionResult::journal_failed||mutations||!value)return 1;
    fail_journal=false;
    if(adopt(b,r)!=TransactionResult::completed||value||r.stage!=JournalStage::change_verified||mutations!=1)return 2;
    auto changed=original.original;changed.bytes[0]=66;value=changed;
    if(restore(b,r)!=TransactionResult::conflict||value!=changed||mutations!=1)return 3;
    value.reset();
    if(restore(b,r)!=TransactionResult::completed||value!=original.original||r.stage!=JournalStage::restored||mutations!=2)return 4;
    r=original;r.stage=JournalStage::intent_recorded;value.reset();
    if(restore(b,r)!=TransactionResult::rejected||value)return 5;
    return 0;
}
