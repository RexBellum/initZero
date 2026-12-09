#pragma once
#include "initzero/recovery.hpp"
#include "initzero/profile_protection.hpp"
#include <filesystem>
#include <optional>
namespace initzero {
// Read-only review; no protection classification is inferred from file names.
struct ProductionReview { bool evidence_complete=false; bool history_clear=false; std::wstring reason; ProtectionClass classification=ProtectionClass::unknown; std::optional<RecoveryRecord> snapshot; };
ProductionReview inspect_production_candidate(const std::wstring& name,const std::filesystem::path& root,const ProfileStore* profiles=nullptr,const Bindings* bindings=nullptr,const std::string& app_id={},bool owner_reviewed=false);
}
