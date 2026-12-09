#include "initzero/managed_catalog.hpp"
#include <set>
#include "initzero/production_policy.hpp"
#include <sstream>
#include "initzero/recovery_codec.hpp"
namespace initzero {
ManagedCatalog project_managed_catalog(std::span<const RecoveryRecord> latest,RecoveryScope scope){
    ManagedCatalog out;std::set<std::wstring> ids;
    if(scope!=RecoveryScope::sandbox&&scope!=RecoveryScope::production_run)return {};
    std::vector<ProductionSource> sources;std::wstring owner;
    for(const auto& r:latest){
        if(r.scope!=scope||r.owner_sid.empty()||r.registry_view!=64||r.transaction_id.empty()||r.original.value_name.empty()||!ids.insert(r.transaction_id).second)return {};
        if(scope==RecoveryScope::production_run){
            std::ostringstream encoded;std::string error;
            if(!write_recovery(encoded,r,error))return {};
            if(owner.empty())owner=r.owner_sid;
            if(owner!=r.owner_sid)return {};
            for(auto c:r.original.value_name)if(c<32||c>126)return {};
        }
        if(r.stage==JournalStage::restored)continue;
        if(r.stage!=JournalStage::change_verified)return {};
        if(scope==RecoveryScope::production_run){
            ProductionSource source{r.owner_sid,r.original.value_name,r.registry_view};
            for(const auto& other:sources)if(same_production_source(source,other))return {};
            sources.push_back(std::move(source));
        }
        out.active.push_back({r.transaction_id,r.original.value_name});
    }
    out.valid=true;return out;
}
}
