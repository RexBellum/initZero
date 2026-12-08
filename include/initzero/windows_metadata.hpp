#pragma once
#include "initzero/inventory.hpp"
namespace initzero {
struct FileMetadata {
    std::wstring company, product;
    enum class Trust { unavailable, passed, no_signature, failed };
    Trust trust=Trust::unavailable;
};
FileMetadata inspect_executable(const std::wstring& path);
}
