#include "initzero/bindings.hpp"
#include <sstream>
using namespace initzero;
int main(){
    ProfileStore s;s.catalog={"editor","steam"};Bindings b;std::string e;
    std::wistringstream good(L"initZero-bindings 1\neditor \"C:\\Program Files\\Editor\\editor.exe\"\n");
    if(!read_bindings(good,s,b,e)||b.at("editor")!=L"C:\\Program Files\\Editor\\editor.exe") return 1;
    for(auto text:{L"initZero-bindings 2\n",L"initZero-bindings 1\nunknown \"C:\\a.exe\"\n",L"initZero-bindings 1\neditor \"relative.exe\"\n",L"initZero-bindings 1\neditor \"C:\\a.exe\"\nsteam \"c:/A.EXE\"\n"}) {
        std::wistringstream bad(text);
        if(read_bindings(bad,s,b,e)||b.size()!=1||!b.contains("editor")) return 2;
    }
    return 0;
}
