#include "initzero/windows_startup.hpp"
#include <iostream>
#include <string_view>
#include <map>
#include "initzero/windows_metadata.hpp"
#include "initzero/windows_processes.hpp"
int wmain(int argc,wchar_t** argv) {
    bool metadata=false;
    for(int i=1;i<argc;++i) {
        if(std::wstring_view(argv[i])==L"--metadata") metadata=true;
        else { std::wcerr<<L"Usage: initZero.exe [--metadata]\n"; return 2; }
    }
    std::map<std::wstring,initzero::FileMetadata> cache;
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
        if(metadata && !e.executable.empty()) {
            auto [it,inserted]=cache.try_emplace(e.executable);
            if(inserted) it->second=initzero::inspect_executable(e.executable);
            const auto& m=it->second;
            if(!m.company.empty()) std::wcout<<L" | company claim: "<<m.company;
            if(!m.product.empty()) std::wcout<<L" | product: "<<m.product;
            using T=initzero::FileMetadata::Trust;
            std::wcout<<L" | "<<(m.trust==T::passed?L"offline trust passed":m.trust==T::no_signature?L"no signature found":m.trust==T::failed?L"trust check failed":L"trust unavailable");
        }
        if(e.possible_duplicate) std::wcout<<L" | possible duplicate";
        std::wcout<<L'\n';
    }
    for(const auto& warning:inventory.warnings) std::wcerr<<warning<<L'\n';
    std::wcout<<inventory.entries.size()<<L" candidates; "<<inventory.warnings.size()<<L" warnings. No changes made.\n";
    return inventory.warnings.empty()?0:1;
}
