#include "initzero/production_authorization.hpp"
using namespace initzero;
int main(){
    RecoveryRecord r{{L"Example",1,{65,0,0,0}},JournalStage::captured,L"S-1-5-21-123",64,RecoveryScope::production_run,L"{123}"};
    r.approval={ApprovalStatus::absent};r.executable_path=L"C:\\Example.exe";r.executable_id[0]=1;r.executable_size=1;
    auto p=ProtectionClass::reviewed_nonessential;
    AdoptionConsent c;
    if(c.approve(r,p,false)||c.consume(r,p,{}))return 1;
    if(c.approve(r,ProtectionClass::unknown,true))return 2;
    if(!c.approve(r,p,true)||!c.consume(r,p,{})||c.consume(r,p,{}))return 3;
    auto changed=r;changed.original.bytes[0]=66;
    if(!c.approve(r,p,true)||c.consume(changed,p,{})||c.consume(r,p,{}))return 4;
    changed=r;changed.executable_id[0]=2;
    if(!c.approve(r,p,true)||c.consume(changed,p,{}))return 5;
    changed=r;changed.approval={ApprovalStatus::captured,3,{2,0,0,0,0,0,0,0,0,0,0,0}};
    if(!c.approve(r,p,true)||c.consume(changed,p,{}))return 6;
    if(!c.approve(r,p,true)||c.consume(r,ProtectionClass::protected_app,{}))return 7;
    std::vector<ProductionHistory> h{{{r.owner_sid,L"EXAMPLE",64},L"other",JournalStage::change_verified}};
    if(!c.approve(r,p,true)||c.consume(r,p,h))return 8;
    changed=r;changed.scope=RecoveryScope::sandbox;
    if(c.approve(changed,p,true))return 9;
    return 0;
}
