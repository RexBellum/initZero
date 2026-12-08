#pragma once
#include "initzero/profiles.hpp"
#include <span>
namespace initzero {
// Transactional in-memory edit; failure leaves the original unchanged.
bool edit_profile_store(ProfileStore& store,std::span<const std::string> args,std::string& error);
}
