// MODULE: render/rain_painter
// RESPONSIBILITY: Draw the Matrix rain screensaver over a finished frame.
// DEPENDS ON: render/rain_geometry.h, render/dwrite_font.h, Direct2D
// EXPOSES: paint_rain
#pragma once

#include <d2d1_1.h>

#include <cstdint>

#include "render/dwrite_font.h"

namespace witty {

// Dims the frame and draws falling green glyphs on the cell grid of `font`. Does its own BeginDraw/EndDraw.
// Returns EndDraw's HRESULT (or the first failure). The same `time_ms` gives the same picture.
HRESULT paint_rain(ID2D1DeviceContext* context, const DwriteFont& font, std::uint64_t time_ms);

}  // namespace witty
