#include "initzero/windows_startup.hpp"
#include <iostream>
int main() {
    std::wcout << L"init(0) | Read-only startup inventory\n";
    auto inventory = initzero::scan_run_keys();
    for (const auto& entry : inventory.entries)
        std::wcout << entry.source << L" | " << entry.name << L'\n';
    for (const auto& warning : inventory.warnings) std::wcerr << warning << L'\n';
    std::wcout << L"Candidates only; enabled status not determined. No changes made.\n";
    return inventory.warnings.empty() ? 0 : 1;
}
