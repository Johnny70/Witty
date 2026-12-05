// MODULE: render/image_painter
// RESPONSIBILITY: Draw the images of one pane, either below or above its text.
// DEPENDS ON: render/painter.h, render/image_bitmap_cache.h, vt/graphics/visible_placements.h
// EXPOSES: paint_images
#pragma once

#include <vector>

#include "render/image_bitmap_cache.h"
#include "render/painter.h"
#include "vt/graphics/visible_placements.h"

namespace witty {

// Coordinates are pane-local (the caller has set the transform and clip). Images with a
// negative z-index are drawn when `below_text` is true, all others when it is false.
void paint_images(const Painter& painter, ImageBitmapCache& cache,
                  const std::vector<VisiblePlacement>& placements, bool below_text);

}  // namespace witty
