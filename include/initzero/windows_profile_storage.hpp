#pragma once
#include "initzero/profiles.hpp"
#include "initzero/bindings.hpp"
#include <filesystem>
namespace initzero {
// Local configuration only; no registry or process changes.
bool save_profile_file(const std::filesystem::path& path,const ProfileStore& store,bool create_only,std::string& error);
bool save_binding_file(const std::filesystem::path& path,const ProfileStore& store,const Bindings& bindings,bool create_only,std::string& error);
}
