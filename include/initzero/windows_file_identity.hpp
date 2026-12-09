#pragma once
#include <string>
#include <cstdint>
#include <array>
namespace initzero {
// Observational file identity, not publisher trust or authorization.
struct FileIdentity {
    std::uint64_t volume{};
    std::array<unsigned char,16> file_id{};
    std::uint64_t size{},last_write{};
    bool operator==(const FileIdentity&) const = default;
};
bool query_file_identity(const std::wstring& path,FileIdentity& result,std::string& error);
}
