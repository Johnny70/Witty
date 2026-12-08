// MODULE: render/software_pane_painter
// RESPONSIBILITY: Draw one terminal pane (images, cell backgrounds, text, decorations, thin cursor, focus border) on a PixelCanvas.
// DEPENDS ON: render/scene_view.h, render/pixel_canvas.h, render/glyph_source.h
// EXPOSES: paint_pane_software
#pragma once

#include "render/glyph_source.h"
#include "render/pixel_canvas.h"
#include "render/scene_view.h"

namespace witty {

// Images (`pane.placements`) are drawn by software_image_painter.h: below the text when their z-index is negative.
void paint_pane_software(PixelCanvas& canvas, GlyphSource& font, const Theme& theme, const PaneView& pane,
                         bool mark_focus);

}  // namespace witty
