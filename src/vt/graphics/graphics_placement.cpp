// MODULE: vt/graphics/graphics_placement
// RESPONSIBILITY: Implementation of build_placement and advance_cursor_past.
// DEPENDS ON: vt/graphics/graphics_placement.h
// EXPOSES: see graphics_placement.h
#include "vt/graphics/graphics_placement.h"

#include <algorithm>

namespace witty {

namespace {

int cells_for(int pixels, int cell_pixels) { return std::max(1, (pixels + cell_pixels - 1) / cell_pixels); }

// Keeps the aspect ratio of the cropped image when only one of columns/rows is given.
void choose_display_size(const GraphicsCommand& command, int cell_width, int cell_height,
                         Placement& placement) {
    long source_width = placement.source_width;
    long source_height = placement.source_height;
    if (command.columns > 0 && command.rows > 0) {
        placement.display_width = command.columns * cell_width;
        placement.display_height = command.rows * cell_height;
    } else if (command.columns > 0) {
        placement.display_width = command.columns * cell_width;
        placement.display_height = static_cast<int>(source_height * placement.display_width / source_width);
    } else if (command.rows > 0) {
        placement.display_height = command.rows * cell_height;
        placement.display_width = static_cast<int>(source_width * placement.display_height / source_height);
    } else {
        placement.display_width = placement.source_width;
        placement.display_height = placement.source_height;
    }
    placement.display_width = std::max(1, placement.display_width);
    placement.display_height = std::max(1, placement.display_height);
}

}  // namespace

bool build_placement(const GraphicsCommand& command, const std::shared_ptr<const Image>& image,
                     const Screen& screen, Placement& placement, std::string& error) {
    placement = Placement{};
    placement.image = image;
    placement.placement_id = command.placement_id;
    placement.z_index = command.z_index;
    placement.source_x = command.source_x;
    placement.source_y = command.source_y;
    placement.source_width = command.source_width > 0 ? command.source_width : image->width - command.source_x;
    placement.source_height = command.source_height > 0 ? command.source_height : image->height - command.source_y;
    if (command.source_x < 0 || command.source_y < 0 || placement.source_width <= 0 ||
        placement.source_height <= 0 || placement.source_x + placement.source_width > image->width ||
        placement.source_y + placement.source_height > image->height) {
        error = "EINVAL:crop rectangle is outside the image";
        return false;
    }
    int cell_width = screen.cell_pixel_width();
    int cell_height = screen.cell_pixel_height();
    if (command.cell_offset_x < 0 || command.cell_offset_x >= cell_width || command.cell_offset_y < 0 ||
        command.cell_offset_y >= cell_height) {
        error = "EINVAL:X and Y must be smaller than the cell size";
        return false;
    }
    placement.offset_x = command.cell_offset_x;
    placement.offset_y = command.cell_offset_y;
    choose_display_size(command, cell_width, cell_height, placement);
    placement.columns = cells_for(placement.display_width + placement.offset_x, cell_width);
    placement.rows = cells_for(placement.display_height + placement.offset_y, cell_height);
    placement.anchor_row_id = screen.scrollback_pushed_total() + screen.cursor_row();
    placement.column = screen.cursor_column();
    return true;
}

void advance_cursor_past(Screen& screen, const Placement& placement) {
    for (int row = 1; row < placement.rows; ++row) {
        screen.line_feed();
    }
    int column = std::min(placement.column + placement.columns, screen.columns() - 1);
    screen.move_cursor_to(screen.cursor_row(), column);
}

}  // namespace witty
