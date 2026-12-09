#include "initzero/windows_production_review.hpp"
#include "initzero/windows_protection.hpp"
#include "initzero/windows_adoption_review.hpp"
#include "initzero/windows_startup.hpp"
#include "initzero/windows_registry_capture.hpp"
#include "initzero/windows_approval_capture.hpp"
#include "initzero/windows_journal_catalog.hpp"
#include "initzero/windows_transaction_lock.hpp"
#include "initzero/production_policy.hpp"
#include "initzero/managed_catalog.hpp"
#include <windows.h>
#include <objbase.h>
#include <cstring>
#include "initzero/recovery_codec.hpp"
#include <sstream>
namespace initzero {
ProductionReview inspect_production_candidate(const std::wstring& name,const std::filesystem::path& root,const ProfileStore* profiles,const Bindings* bindings,const std::string& app_id,bool owner_reviewed){
    ProductionReview out;std::string error;
    auto fail=[&](const wchar_t* why){out.reason=why;out.classification=ProtectionClass::unknown;out.snapshot.reset();return out;};
    TransactionLock lock;if(!lock.acquire(error))return fail(L"Transaction lock unavailable");
    auto inventory=scan_startup();
    const StartupEntry* entry=nullptr;
    for(const auto& e:inventory.entries){
        if(e.source==L"HKCU Run"&&CompareStringOrdinal(e.name.c_str(),-1,name.c_str(),-1,TRUE)==CSTR_EQUAL){
            if(entry)return fail(L"Ambiguous source");entry=&e;
        }
    }
    if(!entry)return fail(L"Current-user Run entry not found");
    auto protection=screen_application_protection(entry->executable);
    if(protection.classification==ProtectionClass::protected_app){out.classification=protection.classification;out.reason=protection.reason;return out;}
    if(profiles&&bindings){out.classification=classify_profile_candidate(*profiles,*bindings,app_id,entry->executable,protection.reviewable,owner_reviewed);if(out.classification==ProtectionClass::protected_app){out.reason=L"Profile policy protects this application";return out;}}
    FileIdentity identity;
    if(!query_file_identity(entry->executable,identity,error))return fail(L"Executable identity unavailable");
    auto review=review_user_run(inventory,name,entry->executable,identity,false);
    if(review.state==Eligibility::blocked){out.reason=review.reason;return out;}
    RecoveryRecord r;r.scope=RecoveryScope::user_run_backup;
    if(!current_user_sid(r.owner_sid,error)||capture_user_run(name,r.original,error)!=CaptureStatus::found)return fail(L"Source capture unavailable");
    r.approval=capture_user_run_approval(name);
    auto decision=evaluate_production_plan(r,ProtectionClass::unknown,{});
    if(decision!=ProductionDecision::protected_or_unknown)return fail(L"Unsupported recovery evidence");
    out.evidence_complete=true;
    auto catalog=scan_journal_catalog(root,error,RecoveryScope::production_run);
    if(!catalog.permits_production_review())return fail(L"Production journal unavailable or unresolved");
    std::vector<RecoveryRecord> records;
    std::vector<ProductionHistory> history;
    for(const auto& e:catalog.entries){
        RecoveryRecord latest;
        auto status=inspect_journal(root/e.transaction_id,latest,error,RecoveryScope::production_run);
        if((status!=JournalStatus::adopted&&status!=JournalStatus::restored)||latest.transaction_id!=e.transaction_id)return fail(L"Journal changed or invalid");
        history.push_back({{latest.owner_sid,latest.original.value_name,latest.registry_view},latest.transaction_id,latest.stage});
        records.push_back(std::move(latest));
    }
    if(!project_managed_catalog(records,RecoveryScope::production_run).valid)return fail(L"Managed catalog invalid");
    // Hypothetical classification only, to evaluate history independently.
    if(evaluate_production_plan(r,ProtectionClass::reviewed_nonessential,history)!=ProductionDecision::review_required)return fail(L"Source conflict or unresolved history");
    out.history_clear=true;
    if(out.classification==ProtectionClass::reviewed_nonessential){
        RegistrySnapshot fresh;FileIdentity fresh_id;
        if(capture_user_run(name,fresh,error)!=CaptureStatus::found||fresh!=r.original||capture_user_run_approval(name)!=r.approval||!query_file_identity(entry->executable,fresh_id,error)||fresh_id!=identity)return fail(L"Source changed during review");
        if(fresh.type!=REG_SZ||fresh.bytes.size()%sizeof(wchar_t))return fail(L"Invalid command");
        std::wstring command(fresh.bytes.size()/sizeof(wchar_t),L'\0');
        std::memcpy(command.data(),fresh.bytes.data(),fresh.bytes.size());
        if(command.empty()||command.back()!=L'\0')return fail(L"Invalid command");
        command.pop_back();
        if(command.find(L'\0')!=std::wstring::npos||executable_candidate(command)!=entry->executable)return fail(L"Command path changed");
        auto screened=screen_application_protection(entry->executable);
        if(!screened.reviewable)return fail(L"Protection evidence changed");
        GUID g{};wchar_t id[40]{};
        if(FAILED(CoCreateGuid(&g))||!StringFromGUID2(g,id,40))return fail(L"Cannot allocate transaction identity");
        r.scope=RecoveryScope::production_run;r.transaction_id=id;r.executable_path=entry->executable;
        r.executable_id=identity.file_id;r.volume_id=identity.volume;r.executable_size=identity.size;r.executable_last_write=identity.last_write;
        std::ostringstream encoded;
        if(!write_recovery(encoded,r,error))return fail(L"Invalid production snapshot");
        out.snapshot=std::move(r);
    }
    out.reason=out.classification==ProtectionClass::reviewed_nonessential?L"Owner-reviewed profile candidate; production mutation disabled":protection.reason+L"; production authorization disabled";return out;
}
}
