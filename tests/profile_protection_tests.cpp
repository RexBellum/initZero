#include "initzero/profile_protection.hpp"
using namespace initzero;
int main(){
    ProfileStore s;s.catalog.insert("example");s.profiles["gaming"].desired.insert("example");
    Bindings b{{"example",L"C:\\Apps\\Example.exe"}};
    auto classify=[&](bool native,bool owner){return classify_profile_candidate(s,b,"example",b.at("example"),native,owner);};
    if(classify(true,true)!=ProtectionClass::reviewed_nonessential)return 1;
    if(classify(false,true)!=ProtectionClass::unknown||classify(true,false)!=ProtectionClass::unknown)return 2;
    s.persistent.insert("example");if(classify(true,true)!=ProtectionClass::protected_app)return 3;
    s.persistent.clear();s.profiles.clear();s.protected_apps.insert("example");
    if(classify(true,true)!=ProtectionClass::protected_app)return 4;
    s.protected_apps.clear();if(classify(true,true)!=ProtectionClass::unknown)return 5;
    s.profiles["gaming"].desired.insert("example");
    if(classify_profile_candidate(s,b,"example",L"C:\\Apps\\Other.exe",true,true)!=ProtectionClass::unknown)return 6;
    return 0;
}
