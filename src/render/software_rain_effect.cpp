// MODULE: render/software_rain_effect
// RESPONSIBILITY: Implementation of apply_rain_effect.
// DEPENDS ON: render/software_rain_effect.h, render/rain_geometry.h, render/color_f.h
// EXPOSES: see software_rain_effect.h
#include "render/software_rain_effect.h"

#include <algorithm>
#include <cmath>

#include "render/color_f.h"
#include "render/rain_geometry.h"

namespace witty {

namespace {

constexpr float kDimAlpha = 0.85f;  // how much of the terminal behind the rain is hidden
constexpr float kTrailGreen = 1.0f;
constexpr float kTrailBlue = 0.27f;

std::uint32_t dimmed(std::uint32_t pixel) {
    auto keep = [](std::uint32_t channel) {
        return static_cast<std::uint32_t>(std::lround(static_cast<float>(channel) * (1.0f - kDimAlpha)));
    };
    return 0xFF000000u | (keep((pixel >> 16) & 0xFF) << 16) | (keep((pixel >> 8) & 0xFF) << 8) | keep(pixel & 0xFF);
}

void draw_column(PixelCanvas& canvas, GlyphSource& font, int column, int rows, std::uint64_t time_ms) {
    RainColumn shape = rain_column(column);
    int head = rain_head_row(shape, rows, time_ms);
    int first_row = std::max(head - shape.trail_length + 1, 0);
    int last_row = std::min(head, rows - 1);
    int left = static_cast<int>(std::lround(static_cast<float>(column) * font.cell_width()));
    for (int row = first_row; row <= last_row; ++row) {
        float brightness = rain_brightness(head, row, shape.trail_length);
        ColorF color = row == head ? make_color_f(0.80f, 1.0f, 0.84f, 1.0f)
                                   : make_color_f(0.0f, kTrailGreen, kTrailBlue, brightness * brightness);
        int baseline_y = static_cast<int>(std::lround(static_cast<float>(row) * font.cell_height())) + font.baseline();
        char32_t glyph = static_cast<char32_t>(rain_glyph(column, row, time_ms));
        canvas.blend_glyph(left, baseline_y, font.glyph(glyph, true), color);
    }
}

}  // namespace

void apply_rain_effect(PixelCanvas& canvas, GlyphSource& font, std::uint64_t time_ms) {
    canvas.clear_clip();
    std::uint32_t* pixels = canvas.mutable_pixels();
    std::size_t count = static_cast<std::size_t>(canvas.width()) * static_cast<std::size_t>(canvas.height());
    for (std::size_t index = 0; index < count; ++index) {
        pixels[index] = dimmed(pixels[index]);
    }
    int columns = static_cast<int>(std::ceil(static_cast<float>(canvas.width()) / font.cell_width()));
    int rows = static_cast<int>(std::ceil(static_cast<float>(canvas.height()) / font.cell_height()));
    for (int column = 0; column < columns; ++column) {
        draw_column(canvas, font, column, rows, time_ms);
    }
}

}  // namespace witty
