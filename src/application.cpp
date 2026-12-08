#include "initzero/application.hpp"
#include "initzero/windows_startup.hpp"
#include "initzero/windows_processes.hpp"
namespace initzero {
StartupInventory discover_session() {
    auto result=scan_startup();
    correlate_current_session(result);
    return result;
}
}
