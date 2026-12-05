// MODULE: render/rain_painter
// RESPONSIBILITY: Draw the Matrix rain screensaver over a finished frame, reusing one text layout per glyph.
// DEPENDS ON: render/rain_geometry.h, render/dwrite_font.h, Direct2D
// EXPOSES: RainPainter
#pragma once

#include <d2d1_1.h>
#include <dwrite.h>
#include <wrl/client.h>

#include <cstdint>
#include <map>

#include "render/dwrite_font.h"

namespace witty {

class RainPainter {
public:
    // Dims the frame and draws falling green glyphs on the cell grid of `font`. Does its own BeginDraw/EndDraw.
    // Returns EndDraw's HRESULT (or the first failure). The same `time_ms` gives the same picture.
    HRESULT paint(ID2D1DeviceContext* context, const DwriteFont& font, std::uint64_t time_ms);

    // Forget the cached glyph layouts. Call when the font changes (they are made for one font and size).
    void clear();

private:
    // The layout of one glyph, made on first use. nullptr (after a logged failure) when it cannot be made.
    IDWriteTextLayout* layout_for(const DwriteFont& font, wchar_t glyph);

    std::map<wchar_t, Microsoft::WRL::ComPtr<IDWriteTextLayout>> layouts_;
};

}  // namespace witty
