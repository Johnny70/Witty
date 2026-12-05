// MODULE: vt/graphics/visible_placements
// RESPONSIBILITY: Which placements are inside the viewport and where, in cells.
// DEPENDS ON: vt/screen.h, vt/graphics/image.h
// EXPOSES: VisiblePlacement, visible_placements
#pragma once

#include <memory>
#include <vector>

#include "vt/graphics/image.h"
#include "vt/screen.h"

namespace witty {

struct VisiblePlacement {
    std::shared_ptr<const Image> image;
    int column = 0;  // cell of the top-left corner
    int row = 0;     // relative to the top of the viewport, negative = partly scrolled out above
    int offset_x = 0;        // pixel offset inside the first cell
    int offset_y = 0;
    int display_width = 0;   // pixels
    int display_height = 0;
    int source_x = 0;        // crop rectangle in image pixels
    int source_y = 0;
    int source_width = 0;
    int source_height = 0;
    int z_index = 0;
};

// `view_offset` is the number of lines scrolled back from the live screen (0 = live).
// Placements that do not touch the viewport are left out; the order of creation is kept.
std::vector<VisiblePlacement> visible_placements(const Screen& screen, int view_offset);

}  // namespace witty
