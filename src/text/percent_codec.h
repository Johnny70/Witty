// MODULE: text/percent_codec
// RESPONSIBILITY: Percent-encode and decode text so that it contains no spaces, quotes or control characters.
// DEPENDS ON: standard library
// EXPOSES: percent_encode, percent_decode
#pragma once

#include <string>

namespace witty {

// Keeps letters, digits and . _ ~ / : - ; every other byte becomes %HH (upper case hex).
std::string percent_encode(const std::string& text);

// Reverses percent_encode. Returns false (and clears `decoded`) for a malformed %HH or when the
// result would contain a control character (below 0x20 or DEL).
bool percent_decode(const std::string& encoded, std::string& decoded);

}  // namespace witty
