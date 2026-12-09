#pragma once
#include "initzero/eligibility.hpp"
namespace initzero {
// Capture exact opaque bytes, not an interpretation; no registry writes.
ApprovalSnapshot capture_user_run_approval(const std::wstring& name);
}
