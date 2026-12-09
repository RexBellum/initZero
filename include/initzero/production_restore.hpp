#pragma once
#include "initzero/adoption.hpp"
namespace initzero {
// Backend must reload authoritative scoped journal under the transaction lock.
// The observation includes approval continuity and owner/source identity.
enum class RestoreObservation { original_present, absent, conflict, unavailable };
struct ProductionRestoreBackend {
    std::function<bool(RecoveryRecord&)> reload_verified;
    std::function<RestoreObservation(const RecoveryRecord&)> observe;
    std::function<bool(const RecoveryRecord&)> restore_if_absent;
    std::function<bool(const RecoveryRecord&)> append_verified;
};
TransactionResult execute_production_restore(ProductionRestoreBackend&,bool explicit_confirmation,RecoveryRecord&);
}
