#pragma once
#include <string>
#include <vector>
#include <cstdint>
namespace initzero {
// In-memory design model only. No mutation or disk persistence is implemented.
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
};
// An absent value is represented by nullptr. Does not authorize restoration.
RecoveryDecision assess_recovery(const RecoveryRecord& record,const RegistrySnapshot* observed);
}
