// MODULE: render/gl_rain
// RESPONSIBILITY: Implementation of emit_rain_gl, the same look as the Direct2D RainPainter.
// DEPENDS ON: render/gl_rain.h, render/rain_geometry.h
// EXPOSES: see gl_rain.h
#include "render/gl_rain.h"

#include <cmath>

#include "render/rain_geometry.h"

namespace witty {

namespace {

constexpr float kDimAlpha = 0.85f;  // how much of the terminal behind the rain is hidden
constexpr float kTrailGreen = 1.0f;
constexpr float kTrailBlue = 0.27f;

}  // namespace

bool emit_rain_gl(GlBatch& batch, GlyphAtlas& atlas, GlyphSource& font, int width, int height, std::uint64_t time_ms) {
    batch.clear();
    batch.fill_rect(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height), make_color_f(0.0f, 0.0f, 0.0f, kDimAlpha));
    float cell_width = font.cell_width();
    float cell_height = font.cell_height();
    int columns = static_cast<int>(std::ceil(static_cast<float>(width) / cell_width));
    int rows = static_cast<int>(std::ceil(static_cast<float>(height) / cell_height));
    for (int column = 0; column < columns; ++column) {
        RainColumn shape = rain_column(column);
        float head_position = rain_head_position(shape, rows, time_ms);
        float left = std::round(static_cast<float>(column) * cell_width);
        // The whole stream falls as one: the glyph k places behind the head is k cells above it, in pixels, not in rows.
        for (int cells_behind_head = 0; cells_behind_head < shape.trail_length; ++cells_behind_head) {
            float top = (head_position - static_cast<float>(cells_behind_head)) * cell_height;
            if (top <= -cell_height) {
                break;  // this glyph and all further up are above the window
            }
            if (top >= static_cast<float>(height)) {
                continue;
            }
            const AtlasGlyph* glyph = atlas.glyph(font, static_cast<char32_t>(rain_glyph(column, cells_behind_head, time_ms)), true);
            if (glyph == nullptr) {
                return false;
            }
            float brightness = rain_stream_brightness(cells_behind_head, shape.trail_length);
            ColorF color = cells_behind_head == 0 ? make_color_f(0.80f, 1.0f, 0.84f, 1.0f)
                                                  : make_color_f(0.0f, kTrailGreen, kTrailBlue, brightness * brightness);
            batch.glyph(left, top + static_cast<float>(font.baseline()), *glyph, color);
        }
    }
    return true;
}

}  // namespace witty
