#pragma once
#include "initzero/windows_production_review.hpp"
namespace initzero {
struct ProductionPreflight { bool ready=false; std::wstring reason; };
// Rehearses single-use consent and fresh observation, without journal or Registry writes.
ProductionPreflight rehearse_production_consent(const std::wstring& name,const std::filesystem::path& root,const ProfileStore&,const Bindings&,const std::string& app_id);
}
