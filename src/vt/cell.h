// MODULE: vt/cell
// RESPONSIBILITY: Plain data types for one terminal cell: color, style, codepoint, width, marks.
// DEPENDS ON: standard library
// EXPOSES: Color, UnderlineStyle, Style, Cell
#pragma once

#include <array>
#include <cstdint>

namespace witty {

struct Color {
    bool is_default = true;
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;

    bool operator==(const Color&) const = default;
};

enum class UnderlineStyle { None, Single, Double, Curly, Dotted, Dashed };

struct Style {
    Color foreground;
    Color background;
    Color underline_color;  // default means "same as the foreground"
    UnderlineStyle underline = UnderlineStyle::None;
    bool bold = false;
    bool dim = false;
    bool italic = false;
    bool strikethrough = false;
    bool blink = false;  // stored for programs that read it back; the renderer does not blink text
    bool hidden = false;
    bool inverse = false;

    bool operator==(const Style&) const = default;
};

struct Cell {
    char32_t codepoint = U' ';
    Style style;
    std::uint32_t hyperlink = 0;  // id in the screen's HyperlinkTable (OSC 8), 0 = none
    // A wide character fills two cells: the first has `wide`, the second is its `continuation`
    // (blank, same style). Combining marks after the character are kept in `combining` (two at most).
    bool wide = false;
    bool continuation = false;
    std::array<char32_t, 2> combining = {0, 0};
    // Set on the last cell of a row that continues on the next row because of autowrap (not a hard
    // line break). Resize uses it to rejoin lines and copying uses it to not break them.
    bool wrapped = false;
};

}  // namespace witty
