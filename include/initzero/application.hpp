#pragma once
#include "initzero/inventory.hpp"
namespace initzero {
// Synchronous read-only facade. Call from a worker, not the UI thread.
StartupInventory discover_session();
}
