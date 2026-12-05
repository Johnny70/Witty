// MODULE: theme/hex_color
// RESPONSIBILITY: Implementation of hex color parsing.
// DEPENDS ON: theme/hex_color.h
// EXPOSES: see hex_color.h
#include "theme/hex_color.h"

namespace witty {

namespace {

constexpr size_t kHexColorLength = 7;  // '#' and six digits

// Returns -1 when `digit` is not a hex digit.
int hex_value(char digit) {
    if (digit >= '0' && digit <= '9') {
        return digit - '0';
    }
    if (digit >= 'a' && digit <= 'f') {
        return digit - 'a' + 10;
    }
    if (digit >= 'A' && digit <= 'F') {
        return digit - 'A' + 10;
    }
    return -1;
}

}  // namespace

bool parse_hex_color(const std::string& text, Rgb& color) {
    if (text.size() != kHexColorLength || text[0] != '#') {
        return false;
    }
    int values[6] = {};
    for (size_t index = 0; index < 6; ++index) {
        values[index] = hex_value(text[index + 1]);
        if (values[index] < 0) {
            return false;
        }
    }
    color.red = static_cast<std::uint8_t>(values[0] * 16 + values[1]);
    color.green = static_cast<std::uint8_t>(values[2] * 16 + values[3]);
    color.blue = static_cast<std::uint8_t>(values[4] * 16 + values[5]);
    return true;
}

std::string format_hex_color(const Rgb& color) {
    const char* digits = "0123456789abcdef";
    std::string text = "#";
    for (std::uint8_t part : {color.red, color.green, color.blue}) {
        text += digits[part >> 4];
        text += digits[part & 15];
    }
    return text;
}

}  // namespace witty
