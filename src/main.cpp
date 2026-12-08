#include "initzero/windows_startup.hpp"
#include <iostream>
#include "initzero/windows_processes.hpp"
int main() {
    std::wcout << L"init(0) | Read-only startup inventory\n";
    auto inventory=initzero::scan_startup();
    initzero::correlate_current_session(inventory);
    for(const auto& e:inventory.entries) {
        auto state=e.state==initzero::EntryState::enabled?L"enabled trigger":e.state==initzero::EntryState::disabled?L"disabled trigger/task":L"unknown";
        std::wcout<<e.source<<L" | "<<e.name<<L" | "<<state;
        if(!e.executable.empty()) std::wcout<<L" | "<<e.executable;
        if(!e.state_evidence.empty()) std::wcout<<L" | "<<e.state_evidence;
        if(e.task_executables.size()>1) std::wcout<<L" | "<<e.task_executables.size()<<L" executable actions";
        if(!e.matching_pids.empty()) std::wcout<<L" | matching processes: "<<e.matching_pids.size();
        if(e.possible_duplicate) std::wcout<<L" | possible duplicate";
        std::wcout<<L'\n';
    }
    for(const auto& warning:inventory.warnings) std::wcerr<<warning<<L'\n';
    std::wcout<<inventory.entries.size()<<L" candidates; "<<inventory.warnings.size()<<L" warnings. No changes made.\n";
    return inventory.warnings.empty()?0:1;
}
