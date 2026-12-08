#pragma once
#include "initzero/recovery.hpp"
#include <iosfwd>
namespace initzero {
// Bounded binary codec for a single record. Not encrypted or authenticated.
// Callers must not persist real registry commands without protected storage.
bool write_recovery(std::ostream&,const RecoveryRecord&,std::string&);
bool read_recovery(std::istream&,RecoveryRecord&,std::string&);
}
