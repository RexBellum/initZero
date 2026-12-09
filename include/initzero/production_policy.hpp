#pragma once
#include "initzero/recovery.hpp"
#include <span>
namespace initzero {
// A production plan is evidence for review, never permission to mutate.
enum class ProductionDecision { review_required, invalid_record, unresolved_history, duplicate_source, protected_or_unknown };
enum class ProtectionClass { unknown, protected_app, reviewed_nonessential };
struct ProductionSource {
    std::wstring owner_sid;
    std::wstring value_name;
    std::uint32_t registry_view=64;
};
struct ProductionHistory {
    ProductionSource source;
    std::wstring transaction_id;
    JournalStage stage=JournalStage::captured;
};
bool same_production_source(const ProductionSource&,const ProductionSource&);
ProductionDecision evaluate_production_plan(const RecoveryRecord&,ProtectionClass,std::span<const ProductionHistory>);
}
