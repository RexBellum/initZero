#pragma once
#include <filesystem>
#include <string>
namespace initzero {
// Sandbox operations only. Never access a startup key.
bool initialize_production_journal_root(const std::filesystem::path& root,std::string& error);
bool initialize_journal_root(const std::filesystem::path& root,std::string& error);
bool begin_sandbox_transaction(const std::filesystem::path& root,std::wstring& id,std::string& error);
bool restore_sandbox_transaction(const std::filesystem::path& root,const std::wstring& id,std::string& error);
}
