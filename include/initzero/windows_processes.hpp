#pragma once
#include "initzero/inventory.hpp"
namespace initzero {
// Snapshot hints only; never use PIDs from this snapshot to terminate processes.
void correlate_current_session(StartupInventory& inventory);
}
