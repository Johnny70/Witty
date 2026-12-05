// MODULE: text/text_encoding
// RESPONSIBILITY: Convert between UTF-16 (std::wstring holds UTF-16 code units on every platform), UTF-8 (pty) and codepoints.
// DEPENDS ON: log/log.h
// EXPOSES: utf8_from_utf16, utf16_from_utf8, utf16_from_codepoint
#pragma once

#include <string>

namespace witty {

// Returns an empty string (and logs) when the input contains an unpaired surrogate.
std::string utf8_from_utf16(const std::wstring& text);

// Returns an empty string (and logs) when the input is not valid UTF-8.
std::wstring utf16_from_utf8(const std::string& text);

// Returns one UTF-16 code unit, or a surrogate pair for codepoints above U+FFFF.
// Invalid codepoints (surrogates, > U+10FFFF) become U+FFFD.
std::wstring utf16_from_codepoint(char32_t codepoint);

}  // namespace witty
