#include "initzero/windows_startup.hpp"
#include <iostream>
#include <filesystem>
#include <string_view>
#include <fstream>
#include "initzero/profiles.hpp"
namespace {
std::string ascii_id(const wchar_t* input) {
    std::string result;
    for(;*input;++input) { if(*input>127 || *input<0) return {}; result.push_back(static_cast<char>(*input)); }
    return result;
}
int preview(int argc,wchar_t** argv) {
    if(argc<5) { std::cerr<<"Usage: initZero.exe --preview FILE CURRENT TARGET [RUNNING_ID ...]\n"; return 2; }
    std::ifstream file{std::filesystem::path(argv[2])};
    initzero::ProfileStore store; std::string error;
    if(!initzero::read_profiles(file,store,error)) { std::cerr<<error<<'\n'; return 2; }
    auto current=ascii_id(argv[3]),target=ascii_id(argv[4]);
    if(!store.profiles.contains(current)||!store.profiles.contains(target)) { std::cerr<<"Unknown profile\n"; return 2; }
    initzero::AppIds running;
    for(int i=5;i<argc;++i) {
        auto id=ascii_id(argv[i]);
        if(!store.catalog.contains(id)) { std::cerr<<"Unknown running application ID\n"; return 2; }
        running.insert(id);
    }
    auto p=initzero::plan(store.profiles.at(current),store.profiles.at(target),running,store.persistent,store.protected_apps);
    std::cout<<"init(0) | DRY RUN | "<<current<<" -> "<<target<<"\n";
    for(const auto& id:p.close) std::cout<<"CLOSE  "<<id<<'\n';
    for(const auto& id:p.retain) std::cout<<"RETAIN "<<id<<'\n';
    for(const auto& id:p.launch) std::cout<<"LAUNCH "<<id<<'\n';
    std::cout<<"Simulated running IDs; no processes or settings changed.\n";
    return 0;
}
}
#include <string_view>
#include <map>
#include "initzero/windows_metadata.hpp"
#include "initzero/windows_processes.hpp"
int wmain(int argc,wchar_t** argv) {
    if(argc>1 && std::wstring_view(argv[1])==L"--preview") return preview(argc,argv);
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
        auto state=e.state==initzero::EntryState::enabled?L"enabled evidence":e.state==initzero::EntryState::disabled?L"disabled evidence":L"unknown";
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
