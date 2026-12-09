#pragma once
#include "initzero/bindings.hpp"
#include "initzero/production_policy.hpp"
namespace initzero {
// Explicit owner review is separate from normal profile membership.
// Native screening must independently establish that the path is reviewable.
ProtectionClass classify_profile_candidate(const ProfileStore&,const Bindings&,const std::string& app_id,const std::wstring& exact_path,bool native_reviewable,bool owner_reviewed);
}
