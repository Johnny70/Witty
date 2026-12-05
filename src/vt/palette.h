// MODULE: vt/palette
// RESPONSIBILITY: Map a 256-color palette index to an RGB color.
// DEPENDS ON: vt/cell.h, theme/theme.h
// EXPOSES: palette_color
#pragma once

#include "theme/theme.h"
#include "vt/cell.h"

namespace witty {

// Index 0-15: the `ansi` colors, 16-231: 6x6x6 cube, 232-255: grayscale.
// An index outside 0-255 returns the default color (callers validate first).
Color palette_color(int index, const AnsiColors& ansi = kCampbellAnsi);

}  // namespace witty
