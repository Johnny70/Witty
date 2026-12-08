// MODULE: settings_ui/panel_text
// RESPONSIBILITY: UTF-8 helpers for the painted settings window: decode, step over one character, wrap into lines.
// DEPENDS ON: standard library only
// EXPOSES: decode_utf8, previous_char_start, next_char_start, wrap_text, sanitize_line
#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace witty {

// The code points of `text`; a malformed byte becomes U+FFFD.
std::vector<char32_t> decode_utf8(const std::string& text);

// Byte index of the start of the character before / after the one at byte `position` (clamped to the text).
size_t previous_char_start(const std::string& text, size_t position);
size_t next_char_start(const std::string& text, size_t position);

// `text` broken at spaces into lines of at most `max_chars` characters (a longer word gets its own line).
std::vector<std::string> wrap_text(const std::string& text, size_t max_chars);

// `text` with every control character (newline, tab, ...) turned into a space, for single-line boxes.
std::string sanitize_line(const std::string& text);

}  // namespace witty
