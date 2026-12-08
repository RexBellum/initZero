#include "initzero/profiles.hpp"
#include <istream>
#include <ostream>
#include <sstream>
namespace initzero {
namespace {
bool identifier(const std::string& value) {
    if(value.empty() || value.size()>64) return false;
    for(char c:value) if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-')) return false;
    return true;
}
bool subset(const AppIds& ids,const AppIds& catalog) {
    for(const auto& id:ids) if(!catalog.contains(id)) return false;
    return true;
}
bool fail(std::string& error,const std::string& message) { error=message; return false; }
}
bool validate_profiles(const ProfileStore& store,std::string& error) {
    error.clear();
    if(store.catalog.size()>4096 || store.profiles.size()>256) return fail(error,"Configuration limit exceeded");
    for(const auto& id:store.catalog) if(!identifier(id)) return fail(error,"Invalid application ID");
    if(!subset(store.persistent,store.catalog)||!subset(store.protected_apps,store.catalog)) return fail(error,"Unknown global application ID");
    for(const auto& [name,p]:store.profiles) {
        if(!identifier(name)) return fail(error,"Invalid profile ID");
        if(!subset(p.desired,store.catalog)||!subset(p.close_on_exit,p.desired)) return fail(error,"Invalid profile membership");
        for(const auto& id:p.desired) if(store.protected_apps.contains(id)) return fail(error,"Protected application in profile");
    }
    for(const auto& id:store.persistent) if(store.protected_apps.contains(id)) return fail(error,"Protected application cannot be persistent");
    return true;
}
bool read_profiles(std::istream& input,ProfileStore& result,std::string& error) {
    ProfileStore temp;
    std::string line; size_t number=0,total=0;
    if(!std::getline(input,line)) return fail(error,"Missing format header");
    if(!line.empty()&&line.back()=='\r') line.pop_back();
    if(line!="initZero-profiles 1") return fail(error,"Unsupported profile format");
    number=1;
    while(std::getline(input,line)) {
        ++number; total+=line.size()+1;
        if(total>1024*1024 || line.size()>512 || number>20000) return fail(error,"Configuration limit exceeded");
        std::istringstream row(line);
        std::string op,a,b,extra;
        if(!(row>>op)) continue;
        auto bad=[&]{return fail(error,"Invalid record at line "+std::to_string(number));};
        if(!(row>>a)||!identifier(a)) return bad();
        if(op=="app"||op=="persistent"||op=="protected"||op=="profile") {
            if(row>>extra) return bad();
            bool added=false;
            if(op=="app") added=temp.catalog.insert(a).second;
            else if(op=="persistent") added=temp.persistent.insert(a).second;
            else if(op=="protected") added=temp.protected_apps.insert(a).second;
            else added=temp.profiles.try_emplace(a).second;
            if(!added) return bad();
        } else if(op=="want"||op=="close") {
            if(!(row>>b)||!identifier(b)||(row>>extra)||!temp.profiles.contains(a)) return bad();
            auto& p=temp.profiles.at(a);
            if(!(op=="want"?p.desired:p.close_on_exit).insert(b).second) return bad();
        } else return bad();
    }
    if(!input.eof()||input.bad()) return fail(error,"Configuration read failed");
    if(!validate_profiles(temp,error)) return false;
    result=std::move(temp); return true;
}
bool write_profiles(std::ostream& output,const ProfileStore& store,std::string& error) {
    if(!validate_profiles(store,error)) return false;
    std::ostringstream data;
    data<<"initZero-profiles 1\n";
    for(const auto& id:store.catalog) data<<"app "<<id<<'\n';
    for(const auto& id:store.persistent) data<<"persistent "<<id<<'\n';
    for(const auto& id:store.protected_apps) data<<"protected "<<id<<'\n';
    for(const auto& [name,p]:store.profiles) {
        data<<"profile "<<name<<'\n';
        for(const auto& id:p.desired) data<<"want "<<name<<' '<<id<<'\n';
        for(const auto& id:p.close_on_exit) data<<"close "<<name<<' '<<id<<'\n';
    }
    auto value=data.str();
    if(value.size()>1024*1024) return fail(error,"Configuration limit exceeded");
    output<<value;
    if(!output) return fail(error,"Configuration write failed");
    return true;
}
}
