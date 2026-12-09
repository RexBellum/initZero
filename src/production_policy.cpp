#include "initzero/production_policy.hpp"
#include <set>
namespace initzero {
namespace {
// Portable conservative ASCII-only folding. Non-ASCII value names require
// a future Windows ordinal comparison adapter before production authorization.
bool ascii_name(const std::wstring& s){
    if(s.empty()||s.size()>16383)return false;
    for(auto c:s)if(c<32||c>126)return false;
    return true;
}
std::wstring folded(std::wstring s){for(auto& c:s)if(c>=L'A'&&c<=L'Z')c+=L'a'-L'A';return s;}
bool source_valid(const ProductionSource& s){return s.owner_sid.starts_with(L"S-1-")&&s.registry_view==64&&ascii_name(s.value_name);}
}
bool same_production_source(const ProductionSource& a,const ProductionSource& b){
    return a.owner_sid==b.owner_sid&&a.registry_view==b.registry_view&&folded(a.value_name)==folded(b.value_name);
}
ProductionDecision evaluate_production_plan(const RecoveryRecord& r,ProtectionClass protection,std::span<const ProductionHistory> history){
    ProductionSource source{r.owner_sid,r.original.value_name,r.registry_view};
    if(!source_valid(source)||r.scope!=RecoveryScope::user_run_backup||r.stage!=JournalStage::captured||r.original.type!=1||r.original.bytes.empty()||!r.transaction_id.empty())return ProductionDecision::invalid_record;
    if(r.approval.status==ApprovalStatus::absent){
        if(r.approval.type||!r.approval.bytes.empty())return ProductionDecision::invalid_record;
    }else if(r.approval.status==ApprovalStatus::captured){
        const auto& b=r.approval.bytes;
        if(r.approval.type!=3||b.size()!=12||(b[0]!=2&&b[0]!=3)||b[1]||b[2]||b[3])return ProductionDecision::invalid_record;
    }else return ProductionDecision::invalid_record;
    if(protection!=ProtectionClass::reviewed_nonessential)return ProductionDecision::protected_or_unknown;
    std::set<std::wstring> ids;
    std::set<std::wstring> active_names;
    bool duplicate=false;
    for(const auto& h:history){
        if(!source_valid(h.source)||h.source.owner_sid!=source.owner_sid||h.transaction_id.empty()||!ids.insert(h.transaction_id).second)return ProductionDecision::unresolved_history;
        if(h.stage==JournalStage::restored)continue;
        if(h.stage!=JournalStage::change_verified||!active_names.insert(folded(h.source.value_name)).second)return ProductionDecision::unresolved_history;
        if(same_production_source(source,h.source))duplicate=true;
    }
    return duplicate?ProductionDecision::duplicate_source:ProductionDecision::review_required;
}
}
