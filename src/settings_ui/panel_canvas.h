// MODULE: settings_ui/panel_canvas
// RESPONSIBILITY: Drawing helpers for the painted settings window: text in one font, rectangles and frames on a PixelCanvas.
// DEPENDS ON: render/pixel_canvas.h, render/glyph_source.h, theme/theme.h
// EXPOSES: PanelCanvas
#pragma once

#include <string>

#include "render/glyph_source.h"
#include "render/pixel_canvas.h"
#include "theme/theme.h"

namespace witty {

// Everything is in pixels of the canvas; the font decides the size of the whole window.
class PanelCanvas {
public:
    PanelCanvas(PixelCanvas& canvas, GlyphSource& font) : canvas_(canvas), font_(font) {}

    int char_width() const;
    int line_height() const;
    // Width of `text` in pixels (the font is monospace; a wide character still counts as one cell).
    int text_width(const std::string& text) const;
    // The longest start of `text` (in bytes) that is at most `max_width` pixels wide.
    size_t bytes_that_fit(const std::string& text, int max_width) const;

    // (x, y) is the top left of the text line. Text wider than `max_width` (when > 0) is cut off.
    void text(int x, int y, const std::string& text, const Rgb& color, bool bold = false, int max_width = 0);
    void fill(int x, int y, int width, int height, const Rgb& color);
    void frame(int x, int y, int width, int height, const Rgb& color, int thickness = 1);
    void set_clip(int x, int y, int width, int height);
    void clear_clip();

private:
    PixelCanvas& canvas_;
    GlyphSource& font_;
};

}  // namespace witty
