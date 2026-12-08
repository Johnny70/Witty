// MODULE: render/software_pane_painter
// RESPONSIBILITY: Implementation of paint_pane_software.
// DEPENDS ON: render/software_pane_painter.h, render/cell_resolver.h, render/cursor_visibility.h,
//             render/software_decoration_painter.h, render/software_image_painter.h
// EXPOSES: see software_pane_painter.h
#include "render/software_pane_painter.h"

#include <cmath>
#include <vector>

#include "render/cell_resolver.h"
#include "render/color_resolver.h"
#include "render/cursor_visibility.h"
#include "render/software_decoration_painter.h"
#include "render/software_image_painter.h"

namespace witty {

namespace {

constexpr float kThinCursorThickness = 2.0f;
constexpr float kFocusBorderOffset = 2.0f;
constexpr ColorF kFocusBorderColor = {0.30f, 0.55f, 0.85f, 1.0f};

void paint_backgrounds(PixelCanvas& canvas, const std::vector<ResolvedCell>& cells, const PaneView& pane, int row,
                       float cell_width, float cell_height) {
    for (std::size_t column = 0; column < cells.size(); ++column) {
        if (cells[column].colors.background_is_default) {
            continue;
        }
        float left = pane.x + static_cast<float>(column) * cell_width;
        float top = pane.y + static_cast<float>(row) * cell_height;
        canvas.fill_rect(left, top, left + cell_width, top + cell_height, cells[column].colors.background);
    }
}

void paint_text(PixelCanvas& canvas, GlyphSource& font, const std::vector<ResolvedCell>& cells, const PaneView& pane,
                int row) {
    float cell_width = font.cell_width();
    int baseline_y = static_cast<int>(std::lround(pane.y + static_cast<float>(row) * font.cell_height())) + font.baseline();
    for (std::size_t column = 0; column < cells.size(); ++column) {
        const ResolvedCell& cell = cells[column];
        if (cell.continuation || cell.codepoint == U' ') {
            continue;
        }
        int origin_x = static_cast<int>(std::lround(pane.x + static_cast<float>(column) * cell_width));
        canvas.blend_glyph(origin_x, baseline_y, font.glyph(cell.codepoint, cell.bold), cell.colors.foreground);
        for (char32_t mark : cell.combining) {
            if (mark != 0) {
                canvas.blend_glyph(origin_x, baseline_y, font.glyph(mark, cell.bold), cell.colors.foreground);
            }
        }
    }
}

void paint_thin_cursor_software(PixelCanvas& canvas, GlyphSource& font, const Theme& theme, const PaneView& pane) {
    const Screen& screen = *pane.frame.screen;
    CursorShape shape = screen.modes().cursor_shape;
    if (shape == CursorShape::Block || !cursor_is_shown(pane.frame)) {
        return;
    }
    ColorF color = color_from_rgb(theme.cursor.has_value() ? theme.cursor.value() : theme.foreground);
    float width = font.cell_width();
    float height = font.cell_height();
    float left = pane.x + static_cast<float>(screen.cursor_column()) * width;
    float top = pane.y + static_cast<float>(screen.cursor_row()) * height;
    if (shape == CursorShape::Bar) {
        canvas.fill_rect(left, top, left + kThinCursorThickness, top + height, color);
    } else {
        canvas.fill_rect(left, top + height - kThinCursorThickness, left + width, top + height, color);
    }
}

void paint_focus_border(PixelCanvas& canvas, const PaneView& pane) {
    float left = pane.x - kFocusBorderOffset;
    float top = pane.y - kFocusBorderOffset;
    float right = pane.x + pane.width + kFocusBorderOffset;
    float bottom = pane.y + pane.height + kFocusBorderOffset;
    canvas.fill_rect(left, top, right, top + 1.0f, kFocusBorderColor);
    canvas.fill_rect(left, bottom - 1.0f, right, bottom, kFocusBorderColor);
    canvas.fill_rect(left, top, left + 1.0f, bottom, kFocusBorderColor);
    canvas.fill_rect(right - 1.0f, top, right, bottom, kFocusBorderColor);
}

}  // namespace

void paint_pane_software(PixelCanvas& canvas, GlyphSource& font, const Theme& theme, const PaneView& pane,
                         bool mark_focus) {
    if (theme.border_share > 0.0f) {
        // The window shows the border color; the screen inside the border has the theme background.
        canvas.fill_rect(pane.x, pane.y, pane.x + pane.width, pane.y + pane.height, color_from_rgb(theme.background));
    }
    canvas.set_clip(static_cast<int>(std::lround(pane.x)), static_cast<int>(std::lround(pane.y)),
                    static_cast<int>(std::lround(pane.x + pane.width)), static_cast<int>(std::lround(pane.y + pane.height)));
    int rows = pane.frame.screen->rows();
    paint_images_software(canvas, pane.x, pane.y, font.cell_width(), font.cell_height(), pane.placements, true);
    for (int row = 0; row < rows; ++row) {
        std::vector<ResolvedCell> cells = resolve_row(pane.frame, row);
        paint_backgrounds(canvas, cells, pane, row, font.cell_width(), font.cell_height());
        paint_text(canvas, font, cells, pane, row);
        draw_row_decorations(canvas, cells, pane.x, pane.y + static_cast<float>(row) * font.cell_height(),
                             font.cell_width(), font.cell_height());
    }
    paint_images_software(canvas, pane.x, pane.y, font.cell_width(), font.cell_height(), pane.placements, false);
    paint_thin_cursor_software(canvas, font, theme, pane);
    canvas.clear_clip();
    if (mark_focus) {
        paint_focus_border(canvas, pane);
    }
}

}  // namespace witty
