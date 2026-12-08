// MODULE: render/software_image_painter
// RESPONSIBILITY: Draw the images of one pane on a PixelCanvas, below or above its text, scaled and cropped like the Direct2D painter.
// DEPENDS ON: render/pixel_canvas.h, render/png_decoder.h, vt/graphics/visible_placements.h
// EXPOSES: paint_images_software
#pragma once

#include <vector>

#include "render/pixel_canvas.h"
#include "vt/graphics/visible_placements.h"

namespace witty {

// (pane_x, pane_y) is the top left of the pane in canvas pixels; placements are positioned in cells of
// `cell_width` x `cell_height`. Images with a negative z-index are drawn when `below_text` is true, all
// others when it is false. The canvas clip limits the drawing. Decoded images are kept in a small cache
// (the most recently used ones), so an image is decoded once, not every frame. An image that cannot be
// decoded is logged once and skipped.
void paint_images_software(PixelCanvas& canvas, float pane_x, float pane_y, float cell_width, float cell_height,
                           const std::vector<VisiblePlacement>& placements, bool below_text);

}  // namespace witty
