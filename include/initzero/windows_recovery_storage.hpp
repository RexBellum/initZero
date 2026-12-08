#pragma once
#include "initzero/recovery.hpp"
#include <filesystem>
namespace initzero {
// Explicitly selected files only; DPAPI current-user encryption and integrity.
// No registry mutation, no automatic recovery.
bool save_recovery_record(const std::filesystem::path&,const RecoveryRecord&,bool create_only,std::string&);
bool load_recovery_record(const std::filesystem::path&,RecoveryRecord&,std::string&);
}
