// MODULE: vt/graphics/base64
// RESPONSIBILITY: Implementation of decode_base64.
// DEPENDS ON: vt/graphics/base64.h
// EXPOSES: see base64.h
#include "vt/graphics/base64.h"

#include <cstdint>

namespace witty {

namespace {

// Returns 0..63, or -1 for a character outside the alphabet.
int sextet_value(char character) {
    if (character >= 'A' && character <= 'Z') return character - 'A';
    if (character >= 'a' && character <= 'z') return character - 'a' + 26;
    if (character >= '0' && character <= '9') return character - '0' + 52;
    if (character == '+') return 62;
    if (character == '/') return 63;
    return -1;
}

}  // namespace

bool decode_base64(const std::string& text, std::string& output) {
    output.clear();
    size_t length = text.size();
    while (length > 0 && text[length - 1] == '=' && text.size() - length < 2) {
        --length;
    }
    if (length % 4 == 1) {
        return false;
    }
    std::uint32_t buffer = 0;
    int bits = 0;
    for (size_t index = 0; index < length; ++index) {
        int value = sextet_value(text[index]);
        if (value < 0) {
            output.clear();
            return false;
        }
        buffer = (buffer << 6) | static_cast<std::uint32_t>(value);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            output.push_back(static_cast<char>((buffer >> bits) & 0xFF));
        }
    }
    return true;
}

}  // namespace witty
