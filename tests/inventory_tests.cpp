#include "initzero/inventory.hpp"
using namespace initzero;
int main() {
    if(executable_candidate(L"\"C:\\Program Files\\App\\app.exe\" /start")!=L"C:\\Program Files\\App\\app.exe") return 1;
    if(!executable_candidate(L"C:\\Program Files\\App\\app.exe /start").empty()) return 2;
    if(!executable_candidate(L"app.exe").empty()) return 3;
    if(executable_candidate(L"C:\\Apps\\a.exe -x")!=L"C:\\Apps\\a.exe") return 4;
    if(!executable_candidate(L"\"C:\\Apps\\a.exe\"bad").empty()) return 5;
    StartupInventory i;
    i.entries={{L"Run",L"A",L"C:\\Apps\\a.exe"},{L"Folder",L"B",L"c:/apps/A.EXE"},{L"Run",L"C",L""}};
    flag_possible_duplicates(i);
    if(!i.entries[0].possible_duplicate || !i.entries[1].possible_duplicate || i.entries[2].possible_duplicate) return 6;
    return 0;
}
