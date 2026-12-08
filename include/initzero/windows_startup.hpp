#pragma once
#include "initzero/inventory.hpp"
namespace initzero {
StartupInventory scan_startup();
void scan_tasks(StartupInventory& inventory);
}
