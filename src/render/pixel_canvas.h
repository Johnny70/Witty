// MODULE: render/pixel_canvas
// RESPONSIBILITY: A CPU pixel buffer (0xAARRGGBB) with clipped rectangle fill and glyph blending.
// DEPENDS ON: render/color_f.h, render/glyph_source.h
// EXPOSES: PixelCanvas, pack_color
#pragma once

#include <cstdint>
#include <vector>

#include "render/color_f.h"
#include "render/glyph_source.h"

namespace witty {

// Opaque 0xFFRRGGBB from a color with channels 0..1.
std::uint32_t pack_color(const ColorF& color);

class PixelCanvas {
public:
    // Discards the content; every pixel becomes transparent black. Sizes below 1 become 1.
    void resize(int width, int height);
    int width() const { return width_; }
    int height() const { return height_; }
    const std::uint32_t* pixels() const { return pixels_.data(); }
    // For whole-picture filters (effects) that write every pixel themselves.
    std::uint32_t* mutable_pixels() { return pixels_.data(); }
    // Becomes a copy of `other` (size and pixels).
    void assign(const PixelCanvas& other);
    // 0 when (x, y) is outside the canvas.
    std::uint32_t pixel_at(int x, int y) const;

    // Drawing is limited to the clip rectangle (and the canvas). `right` and `bottom` are exclusive.
    void set_clip(int left, int top, int right, int bottom);
    void clear_clip();

    // Edges are rounded to whole pixels.
    void fill_rect(float left, float top, float right, float bottom, const ColorF& color);
    // Draws `glyph` with its pen origin at (origin_x, origin_y), blending `color` by the coverage.
    // The alpha of `color` scales the coverage.
    void blend_glyph(int origin_x, int origin_y, const GlyphBitmap& glyph, const ColorF& color);
    // Lays one premultiplied pixel over (x, y): result = source + destination * (1 - alpha). Nothing outside the clip.
    void blend_premultiplied(int x, int y, std::uint8_t red, std::uint8_t green, std::uint8_t blue, std::uint8_t alpha);

private:
    int width_ = 1;
    int height_ = 1;
    int clip_left_ = 0;
    int clip_top_ = 0;
    int clip_right_ = 1;
    int clip_bottom_ = 1;
    std::vector<std::uint32_t> pixels_ = std::vector<std::uint32_t>(1, 0);
};

}  // namespace witty
