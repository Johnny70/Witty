// MODULE: render/color_resolver
// RESPONSIBILITY: Implementation of color resolution.
// DEPENDS ON: render/color_resolver.h
// EXPOSES: see color_resolver.h
#include "render/color_resolver.h"

#include <utility>


namespace witty {

namespace {

constexpr float kByteScale = 255.0f;
constexpr float kDimMix = 0.5f;  // share of the background mixed into a dim foreground

ColorF from_bytes(int red, int green, int blue) {
    return make_color_f(red / kByteScale, green / kByteScale, blue / kByteScale, 1.0f);
}

ColorF resolve_color(const Color& color, const ColorF& fallback) {
    if (color.is_default) {
        return fallback;
    }
    return from_bytes(color.red, color.green, color.blue);
}

ColorF mix(const ColorF& base, const ColorF& target, float share) {
    return make_color_f(base.r + (target.r - base.r) * share, base.g + (target.g - base.g) * share,
                        base.b + (target.b - base.b) * share, 1.0f);
}

}  // namespace

ColorF color_from_rgb(const Rgb& color) { return from_bytes(color.red, color.green, color.blue); }

bool same_color(const ColorF& left, const ColorF& right) {
    return left.r == right.r && left.g == right.g && left.b == right.b && left.a == right.a;
}

CellColors resolve_cell_colors(const Style& style, bool invert, const Theme& theme) {
    ColorF default_background = color_from_rgb(theme.background);
    ColorF foreground = resolve_color(style.foreground, color_from_rgb(theme.foreground));
    ColorF background = resolve_color(style.background, default_background);
    if (invert) {
        std::swap(foreground, background);
    }
    if (style.dim) {
        foreground = mix(foreground, background, kDimMix);
    }
    CellColors colors;
    colors.foreground = foreground;
    colors.underline = resolve_color(style.underline_color, foreground);
    colors.background = background;
    colors.background_is_default = same_color(background, default_background);
    return colors;
}

}  // namespace witty
