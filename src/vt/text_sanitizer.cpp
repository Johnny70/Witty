// MODULE: vt/text_sanitizer
// RESPONSIBILITY: Implementation of sanitize_text.
// DEPENDS ON: vt/text_sanitizer.h
// EXPOSES: see text_sanitizer.h
#include "vt/text_sanitizer.h"

#include <cstdint>
#include <vector>

#include "vt/utf8_decoder.h"
#include "vt/utf8_encoder.h"

namespace witty {

namespace {

bool is_kept_control(char32_t codepoint, bool keep_line_breaks_and_tabs) {
    return keep_line_breaks_and_tabs && (codepoint == U'\t' || codepoint == U'\n' || codepoint == U'\r');
}

bool is_control(char32_t codepoint) {
    return codepoint < 0x20 || (codepoint >= 0x7F && codepoint <= 0x9F);
}

}  // namespace

std::string sanitize_text(const std::string& bytes, bool keep_line_breaks_and_tabs, size_t max_bytes) {
    Utf8Decoder decoder;
    std::string result;
    std::vector<char32_t> codepoints;
    for (char character : bytes) {
        codepoints.clear();
        decoder.feed(static_cast<std::uint8_t>(character), codepoints);
        for (char32_t codepoint : codepoints) {
            if (is_control(codepoint) && !is_kept_control(codepoint, keep_line_breaks_and_tabs)) {
                continue;
            }
            std::string encoded;
            append_utf8(encoded, codepoint);
            if (result.size() + encoded.size() > max_bytes) {
                return result;
            }
            result += encoded;
        }
    }
    return result;
}

}  // namespace witty
