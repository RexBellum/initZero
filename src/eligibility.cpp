#include "initzero/eligibility.hpp"
namespace initzero {
EligibilityResult assess_eligibility(const StartupEntry& e,const ApprovalSnapshot& a,bool protected_app,bool identity_confirmed){
    if(e.kind!=EntryKind::run||e.source!=L"HKCU Run")return {Eligibility::blocked,L"Unsupported startup source"};
    if(protected_app)return {Eligibility::blocked,L"Protected application"};
    if(e.executable.empty()||!identity_confirmed)return {Eligibility::blocked,L"Executable identity not confirmed"};
    if(e.possible_duplicate)return {Eligibility::blocked,L"Possible duplicate startup source"};
    if(a.status==ApprovalStatus::unavailable)return {Eligibility::blocked,L"Startup approval evidence unavailable"};
    if(a.status==ApprovalStatus::captured&&(a.type!=3||a.bytes.size()!=12))return {Eligibility::blocked,L"Unsupported approval record"};
    if(a.status==ApprovalStatus::captured&&(a.bytes[1]||a.bytes[2]||a.bytes[3]||(a.bytes[0]!=2&&a.bytes[0]!=3)))return {Eligibility::blocked,L"Unrecognized approval marker"};
    return {Eligibility::review_required,L"Explicit review and production safety gates required"};
}
}
