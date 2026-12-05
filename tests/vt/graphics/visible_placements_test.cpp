// MODULE: tests/vt/graphics/visible_placements_test
// RESPONSIBILITY: Test which placements are inside the viewport, also after scrolling into history.
// DEPENDS ON: vt/graphics/visible_placements.h, vt/screen.h
// EXPOSES: main
#include <memory>
#include <string>

#include "check.h"
#include "vt/graphics/visible_placements.h"

namespace {

void add_placement(witty::Screen& screen, std::int64_t anchor_row_id, int column, int rows, int z_index) {
    auto image = std::make_shared<witty::Image>();
    image->id = static_cast<int>(screen.graphics().placements().size()) + 1;
    image->width = 1;
    image->height = 1;
    witty::Placement placement;
    placement.image = image;
    placement.anchor_row_id = anchor_row_id;
    placement.column = column;
    placement.columns = 1;
    placement.rows = rows;
    placement.display_width = 8;
    placement.display_height = 16 * rows;
    placement.source_width = 1;
    placement.source_height = 1;
    placement.z_index = z_index;
    screen.graphics().add_placement(placement);
}

void scroll_lines(witty::Screen& screen, int count) {
    for (int line = 0; line < count; ++line) {
        screen.move_cursor_to(screen.rows() - 1, 0);
        screen.line_feed();
    }
}

int test_placement_on_the_live_screen_is_visible() {
    witty::Screen screen(10, 4);
    add_placement(screen, 1, 2, 1, -3);
    std::vector<witty::VisiblePlacement> visible = witty::visible_placements(screen, 0);
    CHECK(visible.size() == 1 && visible[0].row == 1 && visible[0].column == 2 && visible[0].z_index == -3);
    CHECK(visible[0].display_width == 8 && visible[0].source_width == 1);
    return 0;
}

int test_placement_follows_its_text_into_history() {
    witty::Screen screen(10, 4);
    add_placement(screen, 1, 0, 1, 0);
    scroll_lines(screen, 2);  // row 1 now sits one line above the top of the screen... plus the scroll
    CHECK(screen.scrollback_lines() == 2);
    CHECK(witty::visible_placements(screen, 0).empty());
    std::vector<witty::VisiblePlacement> in_history = witty::visible_placements(screen, 2);
    CHECK(in_history.size() == 1 && in_history[0].row == 1);
    return 0;
}

int test_tall_placement_is_partly_visible_with_a_negative_row() {
    witty::Screen screen(10, 4);
    add_placement(screen, 0, 0, 3, 0);
    scroll_lines(screen, 2);
    std::vector<witty::VisiblePlacement> visible = witty::visible_placements(screen, 0);
    CHECK(visible.size() == 1 && visible[0].row == -2);
    return 0;
}

int test_placement_right_of_the_screen_is_left_out() {
    witty::Screen screen(10, 4);
    add_placement(screen, 0, 10, 1, 0);
    CHECK(witty::visible_placements(screen, 0).empty());
    return 0;
}

int test_creation_order_is_kept() {
    witty::Screen screen(10, 4);
    add_placement(screen, 0, 0, 1, 5);
    add_placement(screen, 1, 0, 1, -5);
    std::vector<witty::VisiblePlacement> visible = witty::visible_placements(screen, 0);
    CHECK(visible.size() == 2 && visible[0].z_index == 5 && visible[1].z_index == -5);
    return 0;
}

}  // namespace

int main() {
    int failures = test_placement_on_the_live_screen_is_visible() + test_placement_follows_its_text_into_history() +
                   test_tall_placement_is_partly_visible_with_a_negative_row() +
                   test_placement_right_of_the_screen_is_left_out() + test_creation_order_is_kept();
    return failures == 0 ? 0 : 1;
}
