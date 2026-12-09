#include "initzero/windows_startup.hpp"
#include "initzero/windows_registry_capture.hpp"
#include "initzero/windows_approval_capture.hpp"
#include "initzero/windows_recovery_storage.hpp"
#include "initzero/windows_journal_catalog.hpp"
#include "initzero/windows_production_review.hpp"
#include "initzero/windows_production_preflight.hpp"
#include "initzero/managed_catalog.hpp"
#include "initzero/windows_sandbox_coordinator.hpp"
#include "initzero/windows_transaction_lock.hpp"
#include <iostream>
#include <filesystem>
#include <string_view>
#include <fstream>
#include "initzero/profiles.hpp"
#include "initzero/profile_edit.hpp"
#include "initzero/windows_profile_storage.hpp"
#include "initzero/bindings.hpp"
#include "initzero/windows_processes.hpp"
#include <windows.h>
#include <locale>
#include <codecvt>
namespace {
std::string ascii_id(const wchar_t* input) {
    std::string result;
    for(;*input;++input) { if(*input>127 || *input<0) return {}; result.push_back(static_cast<char>(*input)); }
    return result;
}
int sandbox_command(int argc,wchar_t** argv){
    auto mode=std::wstring_view(argv[1]);std::string error;std::filesystem::path root;std::wstring id;
    if((mode==L"--sandbox-restore"?argc!=3:argc!=2))return 2;
    if(!initzero::default_journal_root(root,error)){std::cerr<<error<<'\n';return 2;}
    bool ok=mode==L"--journal-init"?initzero::initialize_journal_root(root,error):
        mode==L"--sandbox-begin"?initzero::begin_sandbox_transaction(root,id,error):initzero::restore_sandbox_transaction(root,argv[2],error);
    if(!id.empty())std::wcout<<L"Sandbox transaction: "<<id<<L"\n";
    if(!ok){std::cerr<<error<<'\n';return 2;}
    std::wcout<<L"Operation completed. No startup entries modified.\n";return 0;
}
int managed_status(){
    std::filesystem::path root;std::string error;initzero::TransactionLock lock;
    if(!initzero::default_journal_root(root,error)||!lock.acquire(error)){std::cerr<<error<<'\n';return 2;}
    auto catalog=initzero::scan_journal_catalog(root,error);
    if(!catalog.available){std::cerr<<error<<'\n';return 2;}
    std::vector<initzero::RecoveryRecord> records;
    for(const auto& e:catalog.entries){
        initzero::RecoveryRecord record;
        auto state=initzero::inspect_journal(root/e.transaction_id,record,error);
        if((state!=initzero::JournalStatus::adopted&&state!=initzero::JournalStatus::restored)||record.transaction_id!=e.transaction_id){std::cerr<<"Unresolved journal; catalog unavailable.\n";return 2;}
        records.push_back(std::move(record));
    }
    auto managed=initzero::project_managed_catalog(records);
    if(!managed.valid){std::cerr<<"Invalid managed catalog.\n";return 2;}
    std::wcout<<L"Sandbox managed entries (journal evidence only): "<<managed.active.size()<<L"\n";
    for(const auto& e:managed.active)std::wcout<<e.transaction_id<<L" | "<<e.value_name<<L"\n";
    std::wcout<<L"No production applications managed. No startup changes.\n";return 0;
}
int journal_status(){
    std::string error;std::filesystem::path root;
    if(!initzero::default_journal_root(root,error)){std::cerr<<error<<'\n';return 2;}
    initzero::TransactionLock lock;if(!lock.acquire(error)){std::cerr<<error<<'\n';return 2;}
    auto catalog=initzero::scan_journal_catalog(root,error);
    std::wcout<<L"Journal root: "<<root.wstring()<<L"\n";
    if(!catalog.available){std::cout<<"Journal unavailable: "<<error<<"\n";return 2;}
    for(auto const& e:catalog.entries){
        using S=initzero::JournalStatus;
        auto label=e.status==S::empty?L"empty":e.status==S::incomplete?L"incomplete":e.status==S::adopted?L"adopted":e.status==S::restored?L"restored":L"invalid";
        std::wcout<<e.transaction_id<<L" | "<<label<<L"\n";
    }
    std::wcout<<L"Sandbox transaction gate: "<<(catalog.permits_new_transaction()?L"clear":L"blocked")<<L"\nProduction startup mutation disabled.\n";
    return catalog.permits_new_transaction()?0:1;
}
int recovery_command(int argc,wchar_t** argv) {
    auto mode=std::wstring_view(argv[1]);std::string error;
    if((mode==L"--backup-run"&&argc!=4)||(mode==L"--inspect-backup"&&argc!=3)){
        std::cerr<<"Usage: --backup-run VALUE ABSOLUTE.izr | --inspect-backup ABSOLUTE.izr\n";return 2;
    }
    initzero::RecoveryRecord record;std::wstring sid;
    if(!initzero::current_user_sid(sid,error)){std::cerr<<error<<'\n';return 2;}
    if(mode==L"--backup-run"){
        if(initzero::capture_user_run(argv[2],record.original,error)!=initzero::CaptureStatus::found){std::cerr<<(error.empty()?"Run value absent":error)<<'\n';return 2;}
        record.owner_sid=sid;record.scope=initzero::RecoveryScope::user_run_backup;
        record.approval=initzero::capture_user_run_approval(argv[2]);
        initzero::RegistrySnapshot recheck;
        if(record.approval.status==initzero::ApprovalStatus::unavailable||initzero::capture_user_run(argv[2],recheck,error)!=initzero::CaptureStatus::found||recheck!=record.original||initzero::capture_user_run_approval(argv[2])!=record.approval){std::cerr<<"Cannot verify combined snapshot; no backup written.\n";return 2;}
        std::filesystem::path path(argv[3]);
        if(!initzero::save_recovery_record(path,record,true,error)){std::cerr<<error<<'\n';return 2;}
        initzero::RecoveryRecord verified;
        if(!initzero::load_recovery_record(path,verified,error)||verified.original!=record.original||verified.owner_sid!=sid||verified.registry_view!=64||verified.stage!=record.stage||verified.scope!=record.scope||verified.approval!=record.approval){std::cerr<<"Backup verification failed; file may exist. No Registry changes.\n";return 2;}
        std::cout<<"Encrypted Run and StartupApproved backup saved and verified. No Registry changes.\n";return 0;
    }
    if(!initzero::load_recovery_record(argv[2],record,error)){std::cerr<<error<<'\n';return 2;}
    if((record.scope!=initzero::RecoveryScope::legacy&&record.scope!=initzero::RecoveryScope::user_run_backup)||record.owner_sid.empty()||record.owner_sid!=sid||record.registry_view!=64){std::cerr<<"Backup scope or owner cannot be verified.\n";return 2;}
    initzero::RegistrySnapshot observed;
    auto status=initzero::capture_user_run(record.original.value_name,observed,error);
    if(status==initzero::CaptureStatus::unavailable){std::cerr<<error<<'\n';return 2;}
    std::cout<<"Owner verified; backup scope inferred for legacy records. Current entry: "<<(status==initzero::CaptureStatus::absent?"absent":observed==record.original?"matches backup":"differs from backup")<<". No Registry changes.\n";
    if(record.approval.status==initzero::ApprovalStatus::unavailable)std::cout<<"StartupApproved: not recorded in backup.\n";
    else{auto approval=initzero::capture_user_run_approval(record.original.value_name);std::cout<<"StartupApproved: "<<(approval.status==initzero::ApprovalStatus::unavailable?"unavailable":approval==record.approval?"matches backup":"differs from backup")<<".\n";}
    return 0;
}
int profile_command(int argc,wchar_t** argv) {
    if(argc<3) { std::cerr<<"Usage: initZero.exe --profile-init FILE | --profile-edit FILE OP ID [ARGS] | --profile-list FILE\n"; return 2; }
    auto mode=std::wstring_view(argv[1]);
    std::filesystem::path path(argv[2]);
    initzero::ProfileStore store; std::string error;
    if(mode==L"--profile-init") {
        if(argc!=3) return 2;
        if(!initzero::save_profile_file(path,store,true,error)){std::cerr<<error<<'\n';return 2;}
    } else {
        {std::ifstream file(path);if(!initzero::read_profiles(file,store,error)){std::cerr<<error<<'\n';return 2;}}
        if(mode==L"--profile-list") {
            if(argc!=3) return 2;
            if(!initzero::write_profiles(std::cout,store,error)){std::cerr<<error<<'\n';return 2;}
            return 0;
        }
        std::vector<std::string> args;
        for(int i=3;i<argc;++i) args.push_back(ascii_id(argv[i]));
        if(!initzero::edit_profile_store(store,args,error)||!initzero::save_profile_file(path,store,false,error)){std::cerr<<error<<'\n';return 2;}
    }
    std::cout<<"Profile configuration saved. No Windows startup or process changes.\n";return 0;
}
int live_preview(int argc,wchar_t** argv) {
    if(argc!=6) { std::cerr<<"Usage: initZero.exe --live-preview PROFILES BINDINGS CURRENT TARGET\n"; return 2; }
    std::ifstream file{std::filesystem::path(argv[2])};
    initzero::ProfileStore store; std::string error;
    if(!initzero::read_profiles(file,store,error)) { std::cerr<<error<<'\n'; return 2; }
    std::wifstream bindings_file;
    bindings_file.imbue(std::locale(std::locale::classic(),new std::codecvt_utf8_utf16<wchar_t>));
    bindings_file.open(std::filesystem::path(argv[3]));
    initzero::Bindings bindings;
    if(!initzero::read_bindings(bindings_file,store,bindings,error)) { std::cerr<<error<<'\n'; return 2; }
    auto current=ascii_id(argv[4]),target=ascii_id(argv[5]);
    if(!store.profiles.contains(current)||!store.profiles.contains(target)) { std::cerr<<"Unknown profile\n"; return 2; }
    initzero::StartupInventory inventory;
    std::vector<std::string> ids;
    for(const auto& [id,path]:bindings) { ids.push_back(id); inventory.entries.push_back({L"Binding",L"",path}); }
    initzero::correlate_current_session(inventory);
    initzero::AppIds running;
    for(size_t i=0;i<ids.size();++i) if(!inventory.entries[i].matching_pids.empty()) running.insert(ids[i]);
    auto p=initzero::plan(store.profiles.at(current),store.profiles.at(target),running,store.persistent,store.protected_apps);
    std::cout<<"init(0) | LIVE DRY RUN | "<<current<<" -> "<<target<<"\n";
    for(const auto& id:p.close) std::cout<<"CLOSE CANDIDATE "<<id<<'\n';
    for(const auto& id:p.retain) std::cout<<"RETAIN "<<id<<'\n';
    for(const auto& id:p.launch) {
        if(!bindings.contains(id)) { std::cout<<"UNKNOWN (unbound) "<<id<<'\n'; continue; }
        const auto& path=bindings.at(id);
        DWORD attrs=GetFileAttributesW(path.c_str());
        if(attrs==INVALID_FILE_ATTRIBUTES || (attrs&FILE_ATTRIBUTE_DIRECTORY)) { std::cout<<"UNKNOWN (path unavailable) "<<id<<'\n'; continue; }
        std::cout<<"NOT OBSERVED (possible launch) "<<id<<'\n';
    }
    for(const auto& warning:inventory.warnings) std::wcerr<<warning<<L'\n';
    std::cout<<"Path matches only; absence is not proof of stopped state. No actions executed.\n";
    return inventory.warnings.empty()?0:1;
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
    if(argc==2&&std::wstring_view(argv[1])==L"--production-journal-init"){
        std::filesystem::path root;std::string error;
        if(!initzero::default_production_journal_root(root,error)||!initzero::initialize_production_journal_root(root,error)){std::cerr<<error<<'\n';return 2;}
        std::wcout<<L"Production journal initialized: "<<root.wstring()<<L"\nNo startup changes.\n";return 0;
    }
    if(argc==7&&(std::wstring_view(argv[1])==L"--review-profile-run"||std::wstring_view(argv[1])==L"--preflight-run")){
        if(std::wstring_view(argv[6])!=L"--confirm-nonessential")return 2;
        std::string error;std::filesystem::path root;
        initzero::ProfileStore profiles;initzero::Bindings bindings;
        std::ifstream pf{std::filesystem::path(argv[3])};
        if(!initzero::read_profiles(pf,profiles,error)){std::cerr<<error<<'\n';return 2;}
        std::wifstream bf;bf.imbue(std::locale(std::locale::classic(),new std::codecvt_utf8_utf16<wchar_t>));
        bf.open(std::filesystem::path(argv[4]));
        if(!initzero::read_bindings(bf,profiles,bindings,error)||!initzero::default_production_journal_root(root,error)){std::cerr<<error<<'\n';return 2;}
        if(std::wstring_view(argv[1])==L"--preflight-run"){
            auto preflight=initzero::rehearse_production_consent(argv[2],root,profiles,bindings,ascii_id(argv[5]));
            std::wcout<<L"Preflight: "<<(preflight.ready?L"passed":L"blocked")<<L"\n"<<preflight.reason<<L"\nNo startup or journal changes.\n";
            return preflight.ready?0:1;
        }
        auto review=initzero::inspect_production_candidate(argv[2],root,&profiles,&bindings,ascii_id(argv[5]),true);
        using P=initzero::ProtectionClass;
        std::wcout<<L"Classification: "<<(review.classification==P::reviewed_nonessential?L"owner-reviewed nonessential":review.classification==P::protected_app?L"protected":L"unknown")<<L"\nSource evidence: "<<(review.evidence_complete?L"preliminary checks passed":L"incomplete")<<L"\nHistory: "<<(review.history_clear?L"clear":L"not cleared")<<L"\n"<<review.reason<<L"\nNo startup changes.\n";
        return review.classification==P::reviewed_nonessential&&review.evidence_complete&&review.history_clear?0:1;
    }
    if(argc==3&&std::wstring_view(argv[1])==L"--review-run"){
        std::filesystem::path root;std::string error;
        if(!initzero::default_production_journal_root(root,error)){std::cerr<<error<<'\n';return 2;}
        auto review=initzero::inspect_production_candidate(argv[2],root);
        std::wcout<<L"Source evidence: "<<(review.evidence_complete?L"preliminary checks passed":L"incomplete")<<L"\nHistory: "<<(review.history_clear?L"clear":L"not cleared")<<L"\nBlocked: "<<review.reason<<L"\nNo startup changes.\n";
        return 1;
    }
    if(argc==2&&std::wstring_view(argv[1])==L"--managed-status")return managed_status();
    if(argc>1&&(std::wstring_view(argv[1])==L"--journal-init"||std::wstring_view(argv[1])==L"--sandbox-begin"||std::wstring_view(argv[1])==L"--sandbox-restore"))return sandbox_command(argc,argv);
    if(argc==2&&std::wstring_view(argv[1])==L"--journal-status")return journal_status();
    if(argc>1&&(std::wstring_view(argv[1])==L"--backup-run"||std::wstring_view(argv[1])==L"--inspect-backup"))return recovery_command(argc,argv);
    if(argc>1 && (std::wstring_view(argv[1])==L"--profile-init" || std::wstring_view(argv[1])==L"--profile-edit" || std::wstring_view(argv[1])==L"--profile-list")) return profile_command(argc,argv);
    if(argc>1 && std::wstring_view(argv[1])==L"--live-preview") return live_preview(argc,argv);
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
