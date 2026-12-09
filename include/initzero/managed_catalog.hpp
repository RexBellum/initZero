#pragma once
#include "initzero/recovery.hpp"
#include <span>
namespace initzero {
// Read-only projection of verified journal histories. Never authorizes execution.
struct ManagedEntry { std::wstring transaction_id,value_name; };
struct ManagedCatalog { bool valid=false; std::vector<ManagedEntry> active; };
ManagedCatalog project_managed_catalog(std::span<const RecoveryRecord> latest,RecoveryScope scope=RecoveryScope::sandbox);
}
