// MODULE: render/decoration_painter
// RESPONSIBILITY: Draw underlines (single, double, curly, dotted, dashed) and strikethrough lines.
// DEPENDS ON: render/cell_resolver.h, render/painter.h
// EXPOSES: draw_decorations
#pragma once

#include <vector>

#include "render/cell_resolver.h"
#include "render/painter.h"

namespace witty {

// Draws the decorations of every cell of one screen row, in the cell's underline color.
void draw_decorations(const Painter& painter, const std::vector<ResolvedCell>& cells, int row);

}  // namespace witty
