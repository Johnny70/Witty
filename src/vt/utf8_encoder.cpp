// MODULE: vt/utf8_encoder
// RESPONSIBILITY: Implementation of UTF-8 encoding.
// DEPENDS ON: vt/utf8_encoder.h
// EXPOSES: see utf8_encoder.h
#include "vt/utf8_encoder.h"

namespace witty {

void append_utf8(std::string& output, char32_t codepoint) {
    bool is_surrogate = codepoint >= 0xD800 && codepoint <= 0xDFFF;
    if (is_surrogate || codepoint > 0x10FFFF) {
        codepoint = 0xFFFD;
    }
    if (codepoint < 0x80) {
        output.push_back(static_cast<char>(codepoint));
    } else if (codepoint < 0x800) {
        output.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint < 0x10000) {
        output.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else {
        output.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
}

}  // namespace witty
