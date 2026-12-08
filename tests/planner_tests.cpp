#include "initzero/planner.hpp"
#include <iostream>
using namespace initzero;
int main() {
    Profile work{{"editor", "browser", "security", "notes"}, {"editor", "security"}};
    Profile gaming{{"browser", "steam", "protected-missing"}, {"steam"}};
    auto p = plan(work, gaming, {"editor", "browser", "security", "notes", "manual", "fan"}, {"fan"}, {"security", "protected-missing"});
    if (p.close != AppIds{"editor"} || p.launch != AppIds{"steam"} ||
        p.retain != AppIds{"browser", "security", "notes", "manual", "fan"}) {
        std::cerr << "Transition mismatch\n"; return 1;
    }
    auto empty = plan({}, {}, {}, {}, {});
    if (!empty.close.empty() || !empty.launch.empty() || !empty.retain.empty()) return 2;
    return 0;
}
