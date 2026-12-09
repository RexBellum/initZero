#pragma once
#include "initzero/production_policy.hpp"
#include <optional>
namespace initzero {
// In-process, single-use consent. Not a persistent credential or a security boundary.
// Protection classification must come from an independently trusted policy.
class AdoptionConsent {
    std::optional<RecoveryRecord> approved_;
public:
    AdoptionConsent()=default;
    AdoptionConsent(const AdoptionConsent&)=delete;
    AdoptionConsent& operator=(const AdoptionConsent&)=delete;
    bool approve(const RecoveryRecord& snapshot,ProtectionClass protection,bool explicit_confirmation);
    bool consume(const RecoveryRecord& fresh,ProtectionClass protection,std::span<const ProductionHistory> history);
};
}
