// MODULE: welcome/terminal_text
// RESPONSIBILITY: Implementation of the color and width helpers.
// DEPENDS ON: welcome/terminal_text.h
// EXPOSES: see terminal_text.h
#include "welcome/terminal_text.h"

#include <algorithm>
#include <cmath>

namespace witty {

namespace {

constexpr Rgb kCyan = {0, 220, 255};
constexpr Rgb kViolet = {160, 100, 255};
constexpr Rgb kOrange = {255, 150, 70};

int clamp_channel(int value) { return std::max(0, std::min(255, value)); }

int blend(int from, int to, double amount) { return static_cast<int>(std::lround(from + (to - from) * amount)); }

Rgb blend_colors(const Rgb& from, const Rgb& to, double amount) {
    return {blend(from.red, to.red, amount), blend(from.green, to.green, amount), blend(from.blue, to.blue, amount)};
}

}  // namespace

Rgb gradient_color(double position) {
    double clamped = std::max(0.0, std::min(1.0, position));
    if (clamped < 0.5) {
        return blend_colors(kCyan, kViolet, clamped * 2.0);
    }
    return blend_colors(kViolet, kOrange, (clamped - 0.5) * 2.0);
}

std::string foreground_code(const Rgb& color) {
    return "\x1b[38;2;" + std::to_string(clamp_channel(color.red)) + ";" + std::to_string(clamp_channel(color.green)) +
           ";" + std::to_string(clamp_channel(color.blue)) + "m";
}

int visible_columns(const std::string& text) {
    int columns = 0;
    size_t index = 0;
    while (index < text.size()) {
        unsigned char byte = static_cast<unsigned char>(text[index]);
        if (byte == 0x1b && index + 1 < text.size() && text[index + 1] == '[') {
            index += 2;
            while (index < text.size() && (static_cast<unsigned char>(text[index]) < 0x40 || static_cast<unsigned char>(text[index]) > 0x7e)) {
                ++index;
            }
            ++index;  // the final byte of the sequence
            continue;
        }
        bool continuation_byte = (byte & 0xC0) == 0x80;
        if (!continuation_byte) {
            ++columns;
        }
        ++index;
    }
    return columns;
}

std::string pad_to_columns(const std::string& text, int columns) {
    int missing = columns - visible_columns(text);
    return missing > 0 ? text + std::string(static_cast<size_t>(missing), ' ') : text;
}

}  // namespace witty
