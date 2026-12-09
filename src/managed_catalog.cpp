#include "initzero/managed_catalog.hpp"
#include <set>
namespace initzero {
ManagedCatalog project_managed_catalog(std::span<const RecoveryRecord> latest){
    ManagedCatalog out;std::set<std::wstring> ids;
    for(const auto& r:latest){
        if(r.scope!=RecoveryScope::sandbox||r.owner_sid.empty()||r.registry_view!=64||r.transaction_id.empty()||r.original.value_name.empty()||!ids.insert(r.transaction_id).second)return {};
        if(r.stage==JournalStage::restored)continue;
        if(r.stage!=JournalStage::change_verified)return {};
        out.active.push_back({r.transaction_id,r.original.value_name});
    }
    out.valid=true;return out;
}
}
