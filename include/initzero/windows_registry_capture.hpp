#pragma once
#include "initzero/recovery.hpp"
namespace initzero {
// Fixed scope: HKCU Run, explicit 64-bit view. No write access.
enum class CaptureStatus { found, absent, unavailable };
CaptureStatus capture_user_run(const std::wstring& name,RegistrySnapshot& result,std::string& error);
bool current_user_sid(std::wstring& sid,std::string& error);
}
