#include "initzero/windows_production_preflight.hpp"
#include "initzero/windows_production_probe.hpp"
#include "initzero/production_authorization.hpp"
#include "initzero/windows_transaction_lock.hpp"
#include "initzero/windows_journal_catalog.hpp"
namespace initzero {
ProductionPreflight rehearse_production_consent(const std::wstring& name,const std::filesystem::path& root,const ProfileStore& profiles,const Bindings& bindings,const std::string& app_id){
    auto review=inspect_production_candidate(name,root,&profiles,&bindings,app_id,true);
    if(!review.snapshot)return {false,review.reason};
    AdoptionConsent consent;
    if(!consent.approve(*review.snapshot,review.classification,true))return {false,L"Snapshot consent rejected"};
    auto fresh=inspect_production_candidate(name,root,&profiles,&bindings,app_id,true);
    if(!fresh.snapshot)return {false,fresh.reason};
    // A refresh allocates a new GUID; reuse only the original proposed identity.
    fresh.snapshot->transaction_id=review.snapshot->transaction_id;
    TransactionLock lock;std::string error;
    if(!lock.acquire(error))return {false,L"Transaction lock unavailable"};
    auto catalog=scan_journal_catalog(root,error,RecoveryScope::production_run);
    if(!catalog.permits_production_review())return {false,L"Production history unresolved"};
    std::vector<ProductionHistory> history;
    for(const auto& e:catalog.entries){
        RecoveryRecord r;
        auto state=inspect_journal(root/e.transaction_id,r,error,RecoveryScope::production_run);
        if((state!=JournalStatus::adopted&&state!=JournalStatus::restored)||r.transaction_id!=e.transaction_id||r.transaction_id==fresh.snapshot->transaction_id)return {false,L"Journal conflict"};
        history.push_back({{r.owner_sid,r.original.value_name,r.registry_view},r.transaction_id,r.stage});
    }
    if(!consent.consume(*fresh.snapshot,fresh.classification,history))return {false,L"Consent invalidated by fresh evidence"};
    if(observe_production_run(*fresh.snapshot)!=RestoreObservation::original_present)return {false,L"Live source no longer matches"};
    return {true,L"Consent rehearsal passed; production mutation disabled"};
}
}
