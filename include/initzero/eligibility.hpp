#pragma once
#include "initzero/inventory.hpp"
#include "initzero/recovery.hpp"
namespace initzero {
enum class Eligibility { blocked, review_required };
struct EligibilityResult { Eligibility state=Eligibility::blocked; std::wstring reason; };
// Review is not authorization. No entry is automatically safe.
EligibilityResult assess_eligibility(const StartupEntry&,const ApprovalSnapshot&,bool protected_app,bool identity_confirmed);
}
