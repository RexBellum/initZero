#pragma once
#include "initzero/windows_file_identity.hpp"
namespace initzero {
enum class ServiceEvidence { matched, no_match, unavailable };
ServiceEvidence screen_service_executable(const std::wstring& path);
}
