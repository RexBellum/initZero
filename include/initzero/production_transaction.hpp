#pragma once
#include "initzero/production_authorization.hpp"
#include "initzero/adoption.hpp"
namespace initzero {
// Caller owns the transaction lock and supplies independently verified observations.
// No Windows startup writer is exposed by this portable engine.
struct ProductionBackend {
    std::function<bool(RecoveryRecord&,ProtectionClass&,std::vector<ProductionHistory>&)> refresh;
    std::function<bool(const RecoveryRecord&)> verify_present;
    std::function<bool(const RecoveryRecord&)> verify_absent;
    std::function<bool(const RecoveryRecord&)> remove_if_unchanged;
    std::function<bool(const RecoveryRecord&,bool)> append_verified;
};
TransactionResult execute_production_adoption(ProductionBackend&,AdoptionConsent&,RecoveryRecord&);
}
