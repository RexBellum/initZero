#include "initzero/profile_edit.hpp"
#include <vector>
using namespace initzero;
int main(){
    ProfileStore s;std::string e;
    auto edit=[&](std::vector<std::string> args){return edit_profile_store(s,args,e);};
    if(!edit({"add-app","editor"})||!edit({"add-profile","work"})||!edit({"assign","work","editor","close"})) return 1;
    if(!s.profiles.at("work").close_on_exit.contains("editor")) return 2;
    if(edit({"assign","work","missing"})||edit({"add-profile","bad name"})) return 3;
    if(!edit({"policy","editor","protected"})||s.profiles.at("work").desired.contains("editor")) return 4;
    if(edit({"assign","work","editor"})||!s.protected_apps.contains("editor")) return 5;
    if(!edit({"policy","editor","normal"})||!edit({"assign","work","editor"})||!edit({"unassign","work","editor"})) return 6;
    if(!edit({"delete-profile","work"})||s.profiles.contains("work")) return 7;
    return 0;
}
