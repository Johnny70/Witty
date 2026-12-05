// MODULE: vt/utf8_encoder
// RESPONSIBILITY: Encode codepoints as UTF-8.
// DEPENDS ON: standard library
// EXPOSES: append_utf8
#pragma once

#include <string>

namespace witty {

// Appends the UTF-8 form of `codepoint`. Surrogates and values above U+10FFFF are
// appended as U+FFFD.
void append_utf8(std::string& output, char32_t codepoint);

}  // namespace witty
