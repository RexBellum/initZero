#pragma once
#include "initzero/profiles.hpp"
#include <iosfwd>
namespace initzero {
using Bindings=std::map<std::string,std::wstring>;
// Separate file, versioned UTF-8; explicitly assigned path hints only.
bool read_bindings(std::wistream& input,const ProfileStore& store,Bindings& result,std::string& error);
bool write_bindings(std::wostream& output,const ProfileStore& store,const Bindings& bindings,std::string& error);
}
