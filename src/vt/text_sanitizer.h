// MODULE: vt/text_sanitizer
// RESPONSIBILITY: Turn untrusted bytes from a program into safe UTF-8 text.
// DEPENDS ON: vt/utf8_decoder.h, vt/utf8_encoder.h
// EXPOSES: sanitize_text
#pragma once

#include <cstddef>
#include <string>

namespace witty {

// Decodes `bytes` as UTF-8 (invalid input becomes U+FFFD), drops C0 and C1 control characters and
// DEL (tab, line feed and carriage return are kept when `keep_line_breaks_and_tabs`), and stops
// before the result would exceed `max_bytes`.
std::string sanitize_text(const std::string& bytes, bool keep_line_breaks_and_tabs,
                          size_t max_bytes);

}  // namespace witty
