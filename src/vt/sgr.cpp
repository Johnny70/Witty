// MODULE: vt/sgr
// RESPONSIBILITY: Implementation of SGR parameter handling.
// DEPENDS ON: vt/sgr.h, vt/palette.h
// EXPOSES: see sgr.h
#include "vt/sgr.h"

#include "vt/palette.h"

namespace witty {

namespace {

bool is_byte_value(int value) { return value >= 0 && value <= 255; }

Color rgb_color(int red, int green, int blue) {
    Color color;
    color.is_default = false;
    color.red = static_cast<std::uint8_t>(red);
    color.green = static_cast<std::uint8_t>(green);
    color.blue = static_cast<std::uint8_t>(blue);
    return color;
}

// params[index] is 38, 48 or 58 (separated by ';'). On success `index` moves to the last
// consumed parameter.
bool read_extended_color(const std::vector<int>& params, size_t& index, Color& color,
                         const AnsiColors& ansi) {
    if (index + 1 >= params.size()) {
        return false;
    }
    int mode = params[index + 1];
    if (mode == 5) {
        if (index + 2 >= params.size() || !is_byte_value(params[index + 2])) {
            return false;
        }
        color = palette_color(params[index + 2], ansi);
        index += 2;
        return true;
    }
    if (mode == 2) {
        if (index + 4 >= params.size()) {
            return false;
        }
        int red = params[index + 2];
        int green = params[index + 3];
        int blue = params[index + 4];
        if (!is_byte_value(red) || !is_byte_value(green) || !is_byte_value(blue)) {
            return false;
        }
        color = rgb_color(red, green, blue);
        index += 4;
        return true;
    }
    return false;
}

// The parameters params[begin, end) follow a 38/48/58 and are joined by ':' (mode first).
void read_colon_color(const std::vector<int>& params, size_t begin, size_t end, Color& color,
                      const AnsiColors& ansi) {
    size_t count = end - begin;
    int mode = params[begin];
    if (mode == 5 && count == 2 && is_byte_value(params[begin + 1])) {
        color = palette_color(params[begin + 1], ansi);
    } else if (mode == 2 && (count == 4 || count == 5)) {
        size_t first = begin + count - 3;  // a color space id before the channels is skipped
        int red = params[first] < 0 ? 0 : params[first];
        int green = params[first + 1] < 0 ? 0 : params[first + 1];
        int blue = params[first + 2] < 0 ? 0 : params[first + 2];
        if (is_byte_value(red) && is_byte_value(green) && is_byte_value(blue)) {
            color = rgb_color(red, green, blue);
        }
    }
}

UnderlineStyle underline_style_from_code(int code) {
    switch (code) {
        case 1: return UnderlineStyle::Single;
        case 2: return UnderlineStyle::Double;
        case 3: return UnderlineStyle::Curly;
        case 4: return UnderlineStyle::Dotted;
        case 5: return UnderlineStyle::Dashed;
        default: return UnderlineStyle::None;
    }
}

Color* color_target(Style& style, int code) {
    if (code == 38) {
        return &style.foreground;
    }
    if (code == 48) {
        return &style.background;
    }
    if (code == 58) {
        return &style.underline_color;
    }
    return nullptr;
}

void apply_attribute(Style& style, int code, const AnsiColors& ansi) {
    switch (code) {
        case 0: style = Style{}; break;
        case 1: style.bold = true; break;
        case 2: style.dim = true; break;
        case 3: style.italic = true; break;
        case 4: style.underline = UnderlineStyle::Single; break;
        case 5:
        case 6: style.blink = true; break;
        case 7: style.inverse = true; break;
        case 8: style.hidden = true; break;
        case 9: style.strikethrough = true; break;
        case 21: style.underline = UnderlineStyle::Double; break;
        case 22:
            style.bold = false;
            style.dim = false;
            break;
        case 23: style.italic = false; break;
        case 24: style.underline = UnderlineStyle::None; break;
        case 25: style.blink = false; break;
        case 27: style.inverse = false; break;
        case 28: style.hidden = false; break;
        case 29: style.strikethrough = false; break;
        case 39: style.foreground = Color{}; break;
        case 49: style.background = Color{}; break;
        case 59: style.underline_color = Color{}; break;
        default:
            if (code >= 30 && code <= 37) {
                style.foreground = palette_color(code - 30, ansi);
            } else if (code >= 40 && code <= 47) {
                style.background = palette_color(code - 40, ansi);
            } else if (code >= 90 && code <= 97) {
                style.foreground = palette_color(code - 90 + 8, ansi);
            } else if (code >= 100 && code <= 107) {
                style.background = palette_color(code - 100 + 8, ansi);
            }
            break;
    }
}

bool joined_to_previous(const std::vector<bool>& after_colon, size_t index) {
    return index < after_colon.size() && after_colon[index];
}

// Applies the colon group params[begin, end) whose first parameter is the code.
void apply_colon_group(Style& style, const std::vector<int>& params, size_t begin, size_t end,
                       const AnsiColors& ansi) {
    int code = params[begin];
    if (code == 4) {
        style.underline = underline_style_from_code(params[begin + 1]);
        return;
    }
    Color* target = color_target(style, code);
    if (target != nullptr) {
        read_colon_color(params, begin + 1, end, *target, ansi);
    }
}

}  // namespace

void apply_sgr(Style& style, const std::vector<int>& params, const std::vector<bool>& after_colon,
               const AnsiColors& ansi) {
    if (params.empty()) {
        style = Style{};
        return;
    }
    size_t index = 0;
    while (index < params.size()) {
        size_t group_end = index + 1;
        while (group_end < params.size() && joined_to_previous(after_colon, group_end)) {
            ++group_end;
        }
        if (group_end - index > 1) {
            apply_colon_group(style, params, index, group_end, ansi);
            index = group_end;
            continue;
        }
        int code = params[index] < 0 ? 0 : params[index];
        Color* target = color_target(style, code);
        if (target != nullptr) {
            if (!read_extended_color(params, index, *target, ansi)) {
                return;
            }
        } else {
            apply_attribute(style, code, ansi);
        }
        ++index;
    }
}

}  // namespace witty
