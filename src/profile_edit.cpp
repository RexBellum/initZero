#include "initzero/profile_edit.hpp"
namespace initzero {
bool edit_profile_store(ProfileStore& store,std::span<const std::string> args,std::string& error) {
    auto fail=[&](const char* msg){error=msg;return false;};
    if(args.size()<2) return fail("Missing edit arguments");
    auto next=store;
    const auto& op=args[0];const auto& id=args[1];
    if(op=="add-app" && args.size()==2) {
        if(!next.catalog.insert(id).second) return fail("Application already exists");
    } else if(op=="add-profile" && args.size()==2) {
        if(!next.profiles.try_emplace(id).second) return fail("Profile already exists");
    } else if(op=="delete-profile" && args.size()==2) {
        if(!next.profiles.erase(id)) return fail("Unknown profile");
    } else if((op=="assign"||op=="unassign") && (args.size()==3 || (op=="assign"&&args.size()==4&&args[3]=="close"))) {
        if(!next.profiles.contains(id)||!next.catalog.contains(args[2])) return fail("Unknown profile or application");
        auto& p=next.profiles.at(id);const auto& app=args[2];
        if(op=="assign") {
            p.desired.insert(app);
            if(args.size()==4) p.close_on_exit.insert(app);else p.close_on_exit.erase(app);
        } else {p.desired.erase(app);p.close_on_exit.erase(app);}
    } else if(op=="policy" && args.size()==3) {
        if(!next.catalog.contains(id)) return fail("Unknown application");
        const auto& policy=args[2];
        if(policy!="normal"&&policy!="persistent"&&policy!="protected") return fail("Unknown policy");
        next.persistent.erase(id);next.protected_apps.erase(id);
        if(policy=="persistent") next.persistent.insert(id);
        if(policy=="protected") {
            next.protected_apps.insert(id);
            for(auto& [name,p]:next.profiles){p.desired.erase(id);p.close_on_exit.erase(id);}
        }
    } else return fail("Unknown edit or wrong argument count");
    if(!validate_profiles(next,error)) return false;
    store=std::move(next);return true;
}
}
