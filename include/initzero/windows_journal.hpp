#pragma once
#include "initzero/recovery.hpp"
#include <filesystem>
namespace initzero {
// Append-only sandbox journal: one immutable encrypted file per stage.
// Caller must hold the per-user transaction lock for the entire operation.
// No production startup writes are authorized by this interface.
enum class JournalStatus { empty, incomplete, adopted, restored, invalid };
JournalStatus inspect_journal(const std::filesystem::path& directory,RecoveryRecord& latest,std::string& error,RecoveryScope scope=RecoveryScope::sandbox);
bool append_journal(const std::filesystem::path& directory,const RecoveryRecord& record,std::string& error,RecoveryScope scope=RecoveryScope::sandbox);
}
