#pragma once
#include <string>
#include <vector>
namespace initzero {
enum class EntryState { unknown, enabled, disabled };
enum class EntryKind { run, run_once, startup_file, logon_task, boot_task };
struct StartupEntry {
    std::wstring source, name, executable;
    EntryKind kind = EntryKind::run;
    EntryState state = EntryState::unknown;
    bool possible_duplicate = false;
};
struct StartupInventory {
    std::vector<StartupEntry> entries;
    std::vector<std::wstring> warnings;
};
// Conservative parser: only quoted or whitespace-free absolute .exe paths.
std::wstring executable_candidate(const std::wstring& command);
void flag_possible_duplicates(StartupInventory& inventory);
}
