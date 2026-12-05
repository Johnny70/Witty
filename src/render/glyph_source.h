// MODULE: render/glyph_source
// RESPONSIBILITY: What the software painters need from a font: cell metrics and the coverage bitmap of a character.
// DEPENDS ON: standard library only
// EXPOSES: GlyphBitmap, GlyphSource
#pragma once

#include <cstdint>
#include <vector>

namespace witty {

// 8-bit coverage (0 = nothing, 255 = full). `left` and `top` give the position of the top left corner
// relative to the pen origin on the baseline: `top` pixels above it, `left` pixels to the right of it.
struct GlyphBitmap {
    int width = 0;
    int height = 0;
    int left = 0;
    int top = 0;
    std::vector<std::uint8_t> coverage;  // width * height bytes, row after row
};

class GlyphSource {
public:
    virtual ~GlyphSource() = default;
    virtual float cell_width() const = 0;
    virtual float cell_height() const = 0;
    // Pixels from the top of a cell to the baseline.
    virtual int baseline() const = 0;
    // An empty bitmap (width 0) for characters the font does not have. The reference stays valid until the next call.
    virtual const GlyphBitmap& glyph(char32_t codepoint, bool bold) = 0;
};

}  // namespace witty
