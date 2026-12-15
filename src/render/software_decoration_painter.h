// MODULE: render/software_decoration_painter
// RESPONSIBILITY: Draw underlines (single, double, curly, dotted, dashed) and strikethrough lines on a PixelCanvas.
// DEPENDS ON: render/cell_resolver.h, render/pixel_canvas.h
// EXPOSES: RectFiller, emit_row_decorations, draw_row_decorations
#pragma once

#include <functional>
#include <vector>

#include "render/cell_resolver.h"
#include "render/pixel_canvas.h"

namespace witty {

using RectFiller = std::function<void(float left, float top, float right, float bottom, const ColorF& color)>;

// The same decorations as rectangles handed to `fill`, for painters that are not a PixelCanvas.
void emit_row_decorations(const RectFiller& fill, const std::vector<ResolvedCell>& cells, float left, float row_top,
                          float cell_width, float cell_height);

// Draws the decorations of every cell of one screen row. `row_top` is the pixel row of the top of the row,
// `left` the pixel column of the first cell.
void draw_row_decorations(PixelCanvas& canvas, const std::vector<ResolvedCell>& cells, float left, float row_top,
                          float cell_width, float cell_height);

}  // namespace witty
