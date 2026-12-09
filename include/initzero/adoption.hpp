#pragma once
#include "initzero/recovery.hpp"
#include <functional>
namespace initzero {
// Backend callbacks must be restricted to an explicitly approved entry.
// The experimental driver uses an isolated, non-startup test key only.
enum class Observation { present, absent, unavailable };
struct AdoptionBackend {
    std::function<Observation(RegistrySnapshot&)> observe;
    std::function<bool(const RegistrySnapshot&)> remove_if_matching;
    std::function<bool(const RegistrySnapshot&)> restore_if_absent;
    std::function<bool(const RecoveryRecord&,bool create_only)> persist_verified;
    std::function<bool(const RecoveryRecord&)> matches_identity;
};
enum class TransactionResult { completed, rejected, conflict, journal_failed, verification_failed };
TransactionResult adopt(AdoptionBackend&, RecoveryRecord&);
TransactionResult restore(AdoptionBackend&, RecoveryRecord&);
enum class Reconciliation { unchanged, removed_verified, restored_verified, ambiguous, conflict, rejected };
Reconciliation reconcile(AdoptionBackend&, const RecoveryRecord&);
}
