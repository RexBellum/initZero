#pragma once
#include "initzero/production_policy.hpp"
namespace initzero {
struct ProtectionReview { ProtectionClass classification=ProtectionClass::unknown; std::wstring reason; bool reviewable=false; };
// Negative screening only: absence of protected evidence does not establish safety.
ProtectionReview screen_application_protection(const std::wstring& path);
}
