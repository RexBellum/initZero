#pragma once
#include <string>
#include <vector>
namespace initzero {
struct StartupEntry { std::wstring source, name; };
struct StartupInventory { std::vector<StartupEntry> entries; std::vector<std::wstring> warnings; };
StartupInventory scan_run_keys();
}
