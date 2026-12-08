#include "initzero/recovery_codec.hpp"
#include <sstream>
using namespace initzero;
int main(){
    RecoveryRecord r{{L"Example",2,{65,0,0,0}},JournalStage::intent_recorded};
    std::ostringstream out;std::string error;
    if(!write_recovery(out,r,error))return 1;
    auto bytes=out.str();RecoveryRecord decoded;
    std::istringstream input(bytes);
    if(!read_recovery(input,decoded,error)||decoded.original!=r.original||decoded.stage!=r.stage)return 2;
    for(size_t n=0;n<bytes.size();++n){std::istringstream short_input(bytes.substr(0,n));if(read_recovery(short_input,decoded,error)||decoded.original!=r.original)return 3;}
    std::istringstream extra(bytes+"x");if(read_recovery(extra,decoded,error))return 4;
    bytes[4]=99;std::istringstream bad(bytes);if(read_recovery(bad,decoded,error))return 5;
    r.original.type=4;std::ostringstream invalid;if(write_recovery(invalid,r,error)||!invalid.str().empty())return 6;
    return 0;
}
