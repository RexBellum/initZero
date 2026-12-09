#include "initzero/eligibility.hpp"
using namespace initzero;
int main(){
    StartupEntry e{L"HKCU Run",L"Example",L"C:\\Example.exe"};
    ApprovalSnapshot a{ApprovalStatus::captured,3,std::vector<uint8_t>(12)};
    a.bytes[0]=2;
    if(assess_eligibility(e,a,false,true).state!=Eligibility::review_required)return 1;
    if(assess_eligibility(e,a,true,true).state!=Eligibility::blocked)return 2;
    if(assess_eligibility(e,a,false,false).state!=Eligibility::blocked)return 3;
    a.bytes[0]=99;if(assess_eligibility(e,a,false,true).state!=Eligibility::blocked)return 4;
    a={ApprovalStatus::absent};
    e.possible_duplicate=true;if(assess_eligibility(e,a,false,true).state!=Eligibility::blocked)return 5;
    e.possible_duplicate=false;e.source=L"HKLM Run (64-bit)";
    if(assess_eligibility(e,a,false,true).state!=Eligibility::blocked)return 6;
    e.source=L"HKCU Run";a={};if(assess_eligibility(e,a,false,true).state!=Eligibility::blocked)return 7;
    return 0;
}
