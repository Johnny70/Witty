// MODULE: welcome/terminal_text
// RESPONSIBILITY: Truecolor escape sequences, the welcome color gradient and width helpers for text with escapes.
// DEPENDS ON: standard library
// EXPOSES: Rgb, gradient_color, foreground_code, kResetCode, visible_columns, pad_to_columns
#pragma once

#include <string>

namespace witty {

struct Rgb {
    int red = 0;
    int green = 0;
    int blue = 0;
};

inline constexpr const char* kResetCode = "\x1b[0m";

// Cyan (0.0) through violet (0.5) to orange (1.0). `position` outside 0..1 is clamped.
Rgb gradient_color(double position);

// "ESC[38;2;r;g;bm". Channels outside 0..255 are clamped.
std::string foreground_code(const Rgb& color);

// Columns the text takes on screen: UTF-8 characters, not counting ESC [ ... sequences.
// Every character is assumed to be one column wide.
int visible_columns(const std::string& text);

// `text` followed by spaces up to `columns`; unchanged when it is already that wide or wider.
std::string pad_to_columns(const std::string& text, int columns);

}  // namespace witty
