// MODULE: render/color_resolver
// RESPONSIBILITY: Turn a cell Style into the concrete foreground/background colors to draw.
// DEPENDS ON: vt/cell.h, theme/theme.h, render/color_f.h
// EXPOSES: CellColors, resolve_cell_colors, color_from_rgb, same_color
#pragma once

#include "render/color_f.h"

#include "theme/theme.h"
#include "vt/cell.h"

namespace witty {

struct CellColors {
    ColorF foreground;
    ColorF background;
    ColorF underline;      // underline and strikethrough color
    bool background_is_default;  // true when the background equals the window background
};

// `invert` swaps foreground and background (SGR inverse, selection and cursor use it).
// A dim style mixes the foreground half way into the background.
// Default colors come from `theme`.
CellColors resolve_cell_colors(const Style& style, bool invert, const Theme& theme);

ColorF color_from_rgb(const Rgb& color);

bool same_color(const ColorF& left, const ColorF& right);

}  // namespace witty
