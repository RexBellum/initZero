#pragma once
#include <string>
#include <vector>
#include <cstdint>
namespace initzero {
// Recovery record model; no registry mutation implemented.
enum class JournalStage { captured, intent_recorded, change_verified, restored };
enum class RecoveryDecision { no_action, restore_candidate, conflict, already_restored };
struct RegistrySnapshot {
    // Initial scope: explicit current-user Run value, native registry view.
    std::wstring value_name;
    std::uint32_t type{};
    std::vector<std::uint8_t> bytes;
    bool operator==(const RegistrySnapshot&) const = default;
};
struct RecoveryRecord {
    RegistrySnapshot original;
    JournalStage stage=JournalStage::captured;
    std::wstring owner_sid; // Empty only for legacy/synthetic records.
    std::uint32_t registry_view=64; // Fixed HKCU Run scope.
};
// An absent value is represented by nullptr. Does not authorize restoration.
RecoveryDecision assess_recovery(const RecoveryRecord& record,const RegistrySnapshot* observed);
}
