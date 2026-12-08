#include "initzero/planner.hpp"
namespace initzero {
Transition plan(const Profile& current, const Profile& target,
                const AppIds& running, const AppIds& persistent,
                const AppIds& protected_apps) {
    Transition result;
    auto desired = target.desired;
    desired.insert(persistent.begin(), persistent.end());
    for (const auto& id : running) {
        if (!desired.contains(id) && !protected_apps.contains(id) &&
            current.desired.contains(id) && current.close_on_exit.contains(id))
            result.close.insert(id);
        else result.retain.insert(id);
    }
    for (const auto& id : desired)
        if (!running.contains(id) && !protected_apps.contains(id)) result.launch.insert(id);
    return result;
}
}
