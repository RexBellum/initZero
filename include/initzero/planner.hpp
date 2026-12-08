#pragma once
#include <set>
#include <string>
namespace initzero {
using AppIds = std::set<std::string>;
struct Profile { AppIds desired; AppIds close_on_exit; };
struct Transition { AppIds launch, retain, close; };
// IDs must already be resolved and verified. No side effects.
Transition plan(const Profile& current, const Profile& target,
                const AppIds& running, const AppIds& persistent,
                const AppIds& protected_apps);
}
