// MODULE: vt/graphics/visible_placements
// RESPONSIBILITY: Implementation of visible_placements.
// DEPENDS ON: vt/graphics/visible_placements.h
// EXPOSES: see visible_placements.h
#include "vt/graphics/visible_placements.h"

namespace witty {

std::vector<VisiblePlacement> visible_placements(const Screen& screen, int view_offset) {
    std::vector<VisiblePlacement> visible;
    // Line index of the viewport's first row; a placement's line is anchor_row_id - trimmed.
    std::int64_t viewport_top = static_cast<std::int64_t>(screen.scrollback_lines()) - view_offset;
    std::int64_t trimmed = screen.scrollback_trimmed_total();
    for (const Placement& placement : screen.graphics().placements()) {
        std::int64_t row = placement.anchor_row_id - trimmed - viewport_top;
        bool touches_rows = row < screen.rows() && row + placement.rows > 0;
        bool touches_columns = placement.column < screen.columns();
        if (!touches_rows || !touches_columns) {
            continue;
        }
        VisiblePlacement entry;
        entry.image = placement.image;
        entry.column = placement.column;
        entry.row = static_cast<int>(row);
        entry.offset_x = placement.offset_x;
        entry.offset_y = placement.offset_y;
        entry.display_width = placement.display_width;
        entry.display_height = placement.display_height;
        entry.source_x = placement.source_x;
        entry.source_y = placement.source_y;
        entry.source_width = placement.source_width;
        entry.source_height = placement.source_height;
        entry.z_index = placement.z_index;
        visible.push_back(entry);
    }
    return visible;
}

}  // namespace witty
