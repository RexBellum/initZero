#pragma once
#include "initzero/production_restore.hpp"
namespace initzero {
// Read-only native observation; never authorizes Registry mutation.
RestoreObservation observe_production_run(const RecoveryRecord& record);
}
