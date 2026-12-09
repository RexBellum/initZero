#pragma once
#include "initzero/inventory.hpp"
#include "initzero/recovery.hpp"
namespace initzero {
enum class ApprovalStatus { absent, captured, unavailable };
struct ApprovalSnapshot {
    ApprovalStatus status=ApprovalStatus::unavailable;
    std::uint32_t type{};
    std::vector<std::uint8_t> bytes;
    bool operator==(const ApprovalSnapshot&) const = default;
};
enum class Eligibility { blocked, review_required };
struct EligibilityResult { Eligibility state=Eligibility::blocked; std::wstring reason; };
// Review is not authorization. No entry is automatically safe.
EligibilityResult assess_eligibility(const StartupEntry&,const ApprovalSnapshot&,bool protected_app,bool identity_confirmed);
}
