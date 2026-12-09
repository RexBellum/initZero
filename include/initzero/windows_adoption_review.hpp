#pragma once
#include "initzero/eligibility.hpp"
#include "initzero/windows_file_identity.hpp"
namespace initzero {
// Evidence only. Never grants permission to mutate.
EligibilityResult review_user_run(const StartupInventory& inventory,const std::wstring& name,const std::wstring& expected_path,const FileIdentity& expected_identity,bool protected_app);
}
