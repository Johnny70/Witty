// MODULE: render/software_rain_effect
// RESPONSIBILITY: Lay the Matrix rain over a finished picture: dim it and draw the falling glyph columns.
// DEPENDS ON: render/pixel_canvas.h, render/glyph_source.h, render/rain_geometry.h
// EXPOSES: apply_rain_effect
#pragma once

#include <cstdint>

#include "render/glyph_source.h"
#include "render/pixel_canvas.h"

namespace witty {

// Same canvas and time give the same pixels. Glyphs the font does not have are skipped.
void apply_rain_effect(PixelCanvas& canvas, GlyphSource& font, std::uint64_t time_ms);

}  // namespace witty
