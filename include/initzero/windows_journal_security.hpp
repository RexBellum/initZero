#pragma once
#include <filesystem>
#include <string>
namespace initzero {
// Creates a private directory, or validates an existing one without changing its ACL.
bool ensure_private_journal_directory(const std::filesystem::path&,std::string& error);
bool verify_private_journal_object(const std::filesystem::path&,std::string& error);
}
