#pragma once
#include "initzero/windows_journal.hpp"
namespace initzero {
struct JournalSummary {
    std::wstring transaction_id;
    JournalStatus status=JournalStatus::invalid;
};
struct JournalCatalog {
    bool available=false;
    std::vector<JournalSummary> entries;
    bool permits_new_transaction() const;
    bool permits_production_review() const;
};
// Read-only; caller holds TransactionLock for consistent cooperative observations.
JournalCatalog scan_journal_catalog(const std::filesystem::path& root,std::string& error,RecoveryScope scope=RecoveryScope::sandbox);
bool default_production_journal_root(std::filesystem::path& root,std::string& error);
bool default_journal_root(std::filesystem::path& root,std::string& error);
}
