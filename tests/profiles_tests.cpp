#include "initzero/profiles.hpp"
#include <sstream>
using namespace initzero;
int main() {
    ProfileStore store;
    store.catalog={"editor","steam","fan","security"};
    store.persistent={"fan"}; store.protected_apps={"security"};
    store.profiles["work"]={{"editor"},{"editor"}};
    store.profiles["gaming"]={{"steam"},{"steam"}};
    std::string error; std::ostringstream out;
    if(!write_profiles(out,store,error)) return 1;
    ProfileStore loaded; std::istringstream in(out.str());
    if(!read_profiles(in,loaded,error)) return 2;
    std::ostringstream again;
    if(!write_profiles(again,loaded,error)||again.str()!=out.str()) return 3;
    auto p=plan(loaded.profiles.at("work"),loaded.profiles.at("gaming"),{"editor","fan","security"},loaded.persistent,loaded.protected_apps);
    if(p.close!=AppIds{"editor"}||p.launch!=AppIds{"steam"}||p.retain!=AppIds{"fan","security"}) return 4;
    for(const auto* bad:{"initZero-profiles 2\n","initZero-profiles 1\napp x\napp x\n","initZero-profiles 1\nprofile a\nwant a missing\n","initZero-profiles 1\napp x\nprotected x\nprofile a\nwant a x\n","initZero-profiles 1\napp x\nprofile a\nclose a x\n"}) {
        std::istringstream invalid(bad);
        if(read_profiles(invalid,loaded,error)||loaded.catalog!=store.catalog) return 5;
    }
    return 0;
}
