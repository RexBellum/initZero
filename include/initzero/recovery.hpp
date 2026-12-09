#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <array>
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
enum class RecoveryScope : std::uint32_t { legacy=0, user_run_backup=1, sandbox=2, production_run=3 };
enum class ApprovalStatus : std::uint32_t { absent, captured, unavailable };
struct ApprovalSnapshot {
    ApprovalStatus status=ApprovalStatus::unavailable;
    std::uint32_t type{};
    std::vector<std::uint8_t> bytes;
    bool operator==(const ApprovalSnapshot&) const = default;
};
struct RecoveryRecord {
    RegistrySnapshot original;
    JournalStage stage=JournalStage::captured;
    std::wstring owner_sid; // Empty only for legacy/synthetic records.
    std::uint32_t registry_view=64;
    RecoveryScope scope=RecoveryScope::legacy;
    std::wstring transaction_id; // Unique sandbox identity; never a production authorization.
    ApprovalSnapshot approval;
    std::wstring executable_path;
    std::array<std::uint8_t,16> executable_id{};
    std::uint64_t volume_id{}, executable_size{}, executable_last_write{};
};
// An absent value is represented by nullptr. Does not authorize restoration.
RecoveryDecision assess_recovery(const RecoveryRecord& record,const RegistrySnapshot* observed);
}
