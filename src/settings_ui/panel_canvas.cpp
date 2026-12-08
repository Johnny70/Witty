// MODULE: settings_ui/panel_canvas
// RESPONSIBILITY: Implementation of the drawing helpers of the painted settings window.
// DEPENDS ON: settings_ui/panel_canvas.h, settings_ui/panel_text.h
// EXPOSES: see panel_canvas.h
#include "settings_ui/panel_canvas.h"

#include <cmath>

#include "settings_ui/panel_text.h"

namespace witty {

namespace {

ColorF to_color(const Rgb& color) {
    return make_color_f(color.red / 255.0f, color.green / 255.0f, color.blue / 255.0f, 1.0f);
}

}  // namespace

int PanelCanvas::char_width() const { return static_cast<int>(std::lround(font_.cell_width())); }

int PanelCanvas::line_height() const { return static_cast<int>(std::lround(font_.cell_height())); }

int PanelCanvas::text_width(const std::string& text) const {
    return static_cast<int>(decode_utf8(text).size()) * char_width();
}

size_t PanelCanvas::bytes_that_fit(const std::string& text, int max_width) const {
    size_t position = 0;
    int used = 0;
    while (position < text.size()) {
        if (used + char_width() > max_width) {
            break;
        }
        used += char_width();
        position = next_char_start(text, position);
    }
    return position;
}

void PanelCanvas::text(int x, int y, const std::string& text, const Rgb& color, bool bold, int max_width) {
    std::string shown = max_width > 0 ? text.substr(0, bytes_that_fit(text, max_width)) : text;
    ColorF paint = to_color(color);
    int pen = x;
    for (char32_t code : decode_utf8(shown)) {
        const GlyphBitmap& glyph = font_.glyph(code, bold);
        if (glyph.width > 0) {
            canvas_.blend_glyph(pen, y + font_.baseline(), glyph, paint);
        }
        pen += char_width();
    }
}

void PanelCanvas::fill(int x, int y, int width, int height, const Rgb& color) {
    canvas_.fill_rect(static_cast<float>(x), static_cast<float>(y), static_cast<float>(x + width),
                      static_cast<float>(y + height), to_color(color));
}

void PanelCanvas::frame(int x, int y, int width, int height, const Rgb& color, int thickness) {
    fill(x, y, width, thickness, color);
    fill(x, y + height - thickness, width, thickness, color);
    fill(x, y, thickness, height, color);
    fill(x + width - thickness, y, thickness, height, color);
}

void PanelCanvas::set_clip(int x, int y, int width, int height) { canvas_.set_clip(x, y, x + width, y + height); }

void PanelCanvas::clear_clip() { canvas_.clear_clip(); }

}  // namespace witty
