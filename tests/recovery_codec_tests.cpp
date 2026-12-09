#include "initzero/recovery_codec.hpp"
#include <sstream>
using namespace initzero;
int main(){
    RecoveryRecord r{{L"Example",2,{65,0,0,0}},JournalStage::intent_recorded};
    r.owner_sid=L"S-1-5-21-123";r.scope=RecoveryScope::sandbox;r.transaction_id=L"{123}";
    std::ostringstream out;std::string error;
    if(!write_recovery(out,r,error))return 1;
    auto bytes=out.str();RecoveryRecord decoded;
    std::istringstream input(bytes);
    if(!read_recovery(input,decoded,error)||decoded.original!=r.original||decoded.stage!=r.stage||decoded.owner_sid!=r.owner_sid||decoded.registry_view!=64||decoded.scope!=r.scope||decoded.transaction_id!=r.transaction_id)return 2;
    for(size_t n=0;n<bytes.size();++n){std::istringstream short_input(bytes.substr(0,n));if(read_recovery(short_input,decoded,error)||decoded.original!=r.original)return 3;}
    std::istringstream extra(bytes+"x");if(read_recovery(extra,decoded,error))return 4;
    bytes[4]=99;std::istringstream bad(bytes);if(read_recovery(bad,decoded,error))return 5;
    r.original.type=4;std::ostringstream invalid;if(write_recovery(invalid,r,error)||!invalid.str().empty())return 6;
    r.original.type=1;r.registry_view=32;std::ostringstream wrong_view;if(write_recovery(wrong_view,r,error))return 7;
    r.registry_view=64;r.scope=RecoveryScope::user_run_backup;r.transaction_id.clear();r.stage=JournalStage::captured;
    r.approval={ApprovalStatus::captured,3,{3,0,0,0,1,2,3,4,5,6,7,8}};
    std::ostringstream combined;if(!write_recovery(combined,r,error))return 8;
    std::istringstream combined_input(combined.str());if(!read_recovery(combined_input,decoded,error)||decoded.approval!=r.approval)return 9;
    r.approval={ApprovalStatus::absent,3,{}};std::ostringstream invalid_approval;if(write_recovery(invalid_approval,r,error))return 10;
    r.approval={ApprovalStatus::absent};r.scope=RecoveryScope::production_run;r.transaction_id=L"{123}";
    r.executable_path=L"C:\\Example.exe";r.executable_id[0]=1;r.executable_size=123;r.volume_id=0x100000001ULL;
    std::ostringstream production;if(!write_recovery(production,r,error))return 11;
    std::istringstream production_input(production.str());
    if(!read_recovery(production_input,decoded,error)||decoded.scope!=r.scope||decoded.executable_path!=r.executable_path||decoded.executable_id!=r.executable_id||decoded.volume_id!=r.volume_id||decoded.executable_size!=r.executable_size)return 12;
    r.executable_id={};std::ostringstream missing_identity;if(write_recovery(missing_identity,r,error))return 13;
    return 0;
}
