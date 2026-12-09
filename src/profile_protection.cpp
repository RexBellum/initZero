#include "initzero/profile_protection.hpp"
#include <sstream>
namespace initzero {
ProtectionClass classify_profile_candidate(const ProfileStore& store,const Bindings& bindings,const std::string& id,const std::wstring& path,bool native_reviewable,bool owner_reviewed){
    std::string error;std::wostringstream encoded;
    if(!validate_profiles(store,error)||!write_bindings(encoded,store,bindings,error))return ProtectionClass::unknown;
    if(!store.catalog.contains(id)||!bindings.contains(id)||bindings.at(id)!=path||path.empty())return ProtectionClass::unknown;
    if(store.protected_apps.contains(id)||store.persistent.contains(id))return ProtectionClass::protected_app;
    if(!native_reviewable||!owner_reviewed)return ProtectionClass::unknown;
    bool assigned=false;for(const auto& [name,p]:store.profiles)if(p.desired.contains(id))assigned=true;
    return assigned?ProtectionClass::reviewed_nonessential:ProtectionClass::unknown;
}
}
