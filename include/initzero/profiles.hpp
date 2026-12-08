#pragma once
#include "initzero/planner.hpp"
#include <map>
#include <iosfwd>
namespace initzero {
struct ProfileStore {
    AppIds catalog, persistent, protected_apps;
    std::map<std::string, Profile> profiles;
};
// Versioned text format, strict ASCII identifiers, no executable commands.
bool read_profiles(std::istream& input, ProfileStore& result, std::string& error);
bool write_profiles(std::ostream& output, const ProfileStore& store, std::string& error);
bool validate_profiles(const ProfileStore& store, std::string& error);
}
