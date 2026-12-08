#include "initzero/windows_startup.hpp"
#include <iostream>
int main() {
    std::wcout << L"init(0) | Read-only startup inventory\n";
    auto inventory=initzero::scan_startup();
    for(const auto& e:inventory.entries) {
        auto state=e.state==initzero::EntryState::enabled?L"enabled trigger":e.state==initzero::EntryState::disabled?L"disabled trigger/task":L"unknown";
        std::wcout<<e.source<<L" | "<<e.name<<L" | "<<state;
        if(!e.executable.empty()) std::wcout<<L" | "<<e.executable;
        if(e.possible_duplicate) std::wcout<<L" | possible duplicate";
        std::wcout<<L'\n';
    }
    for(const auto& warning:inventory.warnings) std::wcerr<<warning<<L'\n';
    std::wcout<<inventory.entries.size()<<L" candidates; "<<inventory.warnings.size()<<L" warnings. No changes made.\n";
    return inventory.warnings.empty()?0:1;
}
