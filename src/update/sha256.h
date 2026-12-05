// MODULE: update/sha256
// RESPONSIBILITY: SHA-256 of a byte string as lower case hex (portable implementation).
// DEPENDS ON: standard library
// EXPOSES: sha256_hex
#pragma once

#include <string>

namespace witty {

// Returns 64 lower case hex characters.
std::string sha256_hex(const std::string& bytes);

}  // namespace witty
