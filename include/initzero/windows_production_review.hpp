#pragma once
#include "initzero/recovery.hpp"
#include <filesystem>
namespace initzero {
// Read-only review; no protection classification is inferred from file names.
struct ProductionReview { bool evidence_complete=false; bool history_clear=false; std::wstring reason; };
ProductionReview inspect_production_candidate(const std::wstring& name,const std::filesystem::path& root);
}
