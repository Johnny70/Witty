// MODULE: render/cursor_painter
// RESPONSIBILITY: Implementation of cursor visibility and thin cursor shapes.
// DEPENDS ON: render/cursor_painter.h, render/color_resolver.h
// EXPOSES: see cursor_painter.h
#include "render/cursor_painter.h"

#include "render/color_resolver.h"

namespace witty {

namespace {

constexpr float kThinCursorThickness = 2.0f;  // pixels

}  // namespace

void paint_thin_cursor(const Painter& painter, const FrameView& view) {
    const Screen& screen = *view.screen;
    CursorShape shape = screen.modes().cursor_shape;
    if (shape == CursorShape::Block || !cursor_is_shown(view)) {
        return;
    }
    float width = painter.font->cell_width();
    float height = painter.font->cell_height();
    float left = screen.cursor_column() * width;
    float top = screen.cursor_row() * height;
    D2D1_RECT_F area = shape == CursorShape::Bar
                           ? D2D1::RectF(left, top, left + kThinCursorThickness, top + height)
                           : D2D1::RectF(left, top + height - kThinCursorThickness, left + width,
                                         top + height);
    const Theme& theme = screen.theme();
    D2D1_COLOR_F color = theme.cursor.has_value()
                             ? color_from_rgb(theme.cursor.value())
                             : resolve_cell_colors(Style{}, false, theme).foreground;
    painter.brush->SetColor(color);
    painter.context->FillRectangle(area, painter.brush);
}

}  // namespace witty
