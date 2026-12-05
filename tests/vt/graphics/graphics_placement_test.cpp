// MODULE: tests/vt/graphics/graphics_placement_test
// RESPONSIBILITY: Test placement size, anchoring, crop validation and cursor movement.
// DEPENDS ON: vt/graphics/graphics_placement.h
// EXPOSES: main
#include <memory>
#include <string>

#include "check.h"
#include "vt/graphics/graphics_placement.h"

namespace {

std::shared_ptr<const witty::Image> make_image(int width, int height) {
    auto image = std::make_shared<witty::Image>();
    image->id = 1;
    image->width = width;
    image->height = height;
    return image;
}

struct Rig {
    Rig() { screen.set_cell_pixel_size(10, 20); }
    witty::Screen screen{20, 6};
};

int test_automatic_size_uses_pixels_and_rounds_up_to_cells() {
    Rig rig;
    rig.screen.move_cursor_to(2, 3);
    witty::Placement placement;
    std::string error;
    CHECK(witty::build_placement(witty::GraphicsCommand{}, make_image(25, 41), rig.screen, placement, error));
    CHECK(placement.display_width == 25 && placement.display_height == 41);
    CHECK(placement.columns == 3 && placement.rows == 3);
    CHECK(placement.column == 3 && placement.anchor_row_id == rig.screen.scrollback_pushed_total() + 2);
    return 0;
}

int test_columns_only_keeps_the_aspect_ratio() {
    Rig rig;
    witty::GraphicsCommand command;
    command.columns = 4;
    witty::Placement placement;
    std::string error;
    CHECK(witty::build_placement(command, make_image(100, 50), rig.screen, placement, error));
    CHECK(placement.display_width == 40 && placement.display_height == 20 && placement.rows == 1);
    command.columns = 0;
    command.rows = 2;
    CHECK(witty::build_placement(command, make_image(100, 50), rig.screen, placement, error));
    CHECK(placement.display_height == 40 && placement.display_width == 80);
    command.columns = 3;
    CHECK(witty::build_placement(command, make_image(100, 50), rig.screen, placement, error));
    CHECK(placement.display_width == 30 && placement.display_height == 40);
    return 0;
}

int test_crop_is_validated() {
    Rig rig;
    witty::GraphicsCommand command;
    command.source_x = 10;
    command.source_width = 20;
    witty::Placement placement;
    std::string error;
    CHECK(witty::build_placement(command, make_image(40, 10), rig.screen, placement, error));
    CHECK(placement.source_x == 10 && placement.source_width == 20 && placement.source_height == 10);
    command.source_width = 31;  // reaches past the image
    CHECK(!witty::build_placement(command, make_image(40, 10), rig.screen, placement, error));
    CHECK(error.find("EINVAL") == 0);
    command.source_width = 0;
    command.source_x = 40;  // nothing left of the image
    CHECK(!witty::build_placement(command, make_image(40, 10), rig.screen, placement, error));
    return 0;
}

int test_pixel_offset_inside_the_first_cell() {
    Rig rig;  // cells are 10 x 20 pixels
    witty::GraphicsCommand command;
    command.cell_offset_x = 4;
    command.cell_offset_y = 15;
    witty::Placement placement;
    std::string error;
    CHECK(witty::build_placement(command, make_image(10, 20), rig.screen, placement, error));
    CHECK(placement.offset_x == 4 && placement.offset_y == 15);
    CHECK(placement.columns == 2 && placement.rows == 2);  // the shifted image reaches into the next cell
    command.cell_offset_x = 10;  // not smaller than the cell
    CHECK(!witty::build_placement(command, make_image(10, 20), rig.screen, placement, error));
    CHECK(error.find("EINVAL") == 0);
    command.cell_offset_x = 0;
    command.cell_offset_y = -1;
    CHECK(!witty::build_placement(command, make_image(10, 20), rig.screen, placement, error));
    return 0;
}

int test_cursor_ends_on_the_last_row_right_of_the_image() {
    Rig rig;
    rig.screen.move_cursor_to(1, 2);
    witty::Placement placement;
    std::string error;
    CHECK(witty::build_placement(witty::GraphicsCommand{}, make_image(30, 40), rig.screen, placement, error));
    witty::advance_cursor_past(rig.screen, placement);
    CHECK(rig.screen.cursor_row() == 2 && rig.screen.cursor_column() == 5);
    return 0;
}

int test_cursor_stays_inside_the_line() {
    Rig rig;
    rig.screen.move_cursor_to(0, 15);
    witty::Placement placement;
    std::string error;
    CHECK(witty::build_placement(witty::GraphicsCommand{}, make_image(100, 20), rig.screen, placement, error));
    witty::advance_cursor_past(rig.screen, placement);
    CHECK(rig.screen.cursor_column() == 19);
    return 0;
}

}  // namespace

int main() {
    int failures = test_automatic_size_uses_pixels_and_rounds_up_to_cells() +
                   test_columns_only_keeps_the_aspect_ratio() + test_crop_is_validated() +
                   test_pixel_offset_inside_the_first_cell() + test_cursor_ends_on_the_last_row_right_of_the_image() + test_cursor_stays_inside_the_line();
    return failures == 0 ? 0 : 1;
}
