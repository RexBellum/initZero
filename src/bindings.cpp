#include "initzero/bindings.hpp"
#include "initzero/inventory.hpp"
#include <istream>
#include <sstream>
#include <iomanip>
#include <cwctype>
#include <set>
namespace initzero {
bool read_bindings(std::wistream& input,const ProfileStore& store,Bindings& result,std::string& error) {
    Bindings temp; std::set<std::wstring> paths;
    std::wstring line;
    auto fail=[&](const char* message){error=message;return false;};
    if(!std::getline(input,line)) return fail("Missing binding header");
    if(!line.empty()&&line.back()==L'\r') line.pop_back();
    if(line!=L"initZero-bindings 1") return fail("Unsupported binding version");
    size_t total=0;
    while(std::getline(input,line)) {
        total+=line.size()+1;
        if(total>1024*1024||line.size()>32768) return fail("Binding size limit exceeded");
        std::wistringstream row(line);
        std::wstring id,path,extra;
        if(!(row>>id)) continue;
        row>>std::ws;
        if(row.peek()!=L'"'||!(row>>std::quoted(path,L'"',L'|'))||(row>>extra)) return fail("Expected ID and quoted path");
        std::string key;
        for(auto c:id) {if(c<0||c>127) return fail("Invalid binding ID");key.push_back(static_cast<char>(c));}
        if(!store.catalog.contains(key)||path.find_first_of(L"\"|\r\n\t")!=std::wstring::npos||path.find(L'\0')!=std::wstring::npos||
            executable_candidate(L"\""+path+L"\"")!=path||path.find(L'%')!=std::wstring::npos) return fail("Unknown ID or invalid executable path");
        auto normalized=path;
        for(auto& c:normalized) c=c==L'/'?L'\\':static_cast<wchar_t>(std::towlower(c));
        if(!paths.insert(normalized).second||!temp.emplace(key,path).second) return fail("Duplicate binding");
    }
    if(input.bad()||!input.eof()) return fail("Binding read failed");
    result=std::move(temp);error.clear();return true;
}
bool write_bindings(std::wostream& output,const ProfileStore& store,const Bindings& bindings,std::string& error){
    std::wostringstream data;data<<L"initZero-bindings 1\n";
    for(auto const& [id,path]:bindings){
        if(path.find_first_of(L"\"|\r\n\t")!=std::wstring::npos){error="Invalid path";return false;}
        data<<std::wstring(id.begin(),id.end())<<L' '<<std::quoted(path,L'"',L'|')<<L'\n';
    }
    std::wistringstream input(data.str());Bindings checked;
    if(!read_bindings(input,store,checked,error)||checked!=bindings){error="Invalid binding configuration";return false;}
    output<<data.str();if(!output){error="Binding write failed";return false;}return true;
}
}
