#include "initzero/inventory.hpp"
#include <map>
#include <algorithm>
#include <cwctype>
namespace initzero {
namespace {
std::wstring normalized(std::wstring s) {
    for(auto& c:s) { if(c==L'/') c=L'\\'; else c=static_cast<wchar_t>(std::towlower(c)); }
    return s;
}
}
std::wstring executable_candidate(const std::wstring& command) {
    auto start=command.find_first_not_of(L" \t");
    if(start==std::wstring::npos) return {};
    std::wstring path;
    if(command[start]==L'"') {
        auto end=command.find(L'"',start+1);
        if(end==std::wstring::npos || (end+1<command.size() && command[end+1]!=L' ' && command[end+1]!=L'\t')) return {};
        path=command.substr(start+1,end-start-1);
    } else {
        auto end=command.find_first_of(L" \t",start);
        path=command.substr(start,end-start);
    }
    auto n=normalized(path);
    if(n.size()<7 || !std::iswalpha(n[0]) || n[1]!=L':' || n[2]!=L'\\' || !n.ends_with(L".exe")) return {};
    return path;
}
void flag_possible_duplicates(StartupInventory& inventory) {
    std::map<std::wstring,int> counts;
    for(const auto& e:inventory.entries) if(!e.executable.empty()) ++counts[normalized(e.executable)];
    for(auto& e:inventory.entries) e.possible_duplicate=!e.executable.empty() && counts[normalized(e.executable)]>1;
}
}
