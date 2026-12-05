// MODULE: tests/layout/split_layout_test
// RESPONSIBILITY: Test splitting, removing and geometry of SplitLayout, and tab bar hit testing.
// DEPENDS ON: layout/split_layout.h, layout/tab_bar_geometry.h
// EXPOSES: main
#include <stdexcept>

#include "check.h"
#include "layout/split_layout.h"
#include "layout/tab_bar_geometry.h"

namespace {

const witty::Rect kArea = {0, 0, 101, 50};

int test_single_pane_fills_area() {
    witty::SplitLayout layout(1);
    auto rects = layout.compute(kArea, 1);
    CHECK(rects.size() == 1 && rects[0].pane_id == 1);
    CHECK(rects[0].rect.width == 101 && rects[0].rect.height == 50);
    return 0;
}

int test_split_right_divides_width_with_gap() {
    witty::SplitLayout layout(1);
    layout.split(1, witty::SplitDirection::Right, 2);
    auto rects = layout.compute(kArea, 1);
    CHECK(rects.size() == 2);
    CHECK(rects[0].pane_id == 1 && rects[1].pane_id == 2);
    CHECK(rects[0].rect.x == 0 && rects[0].rect.width == 50);
    CHECK(rects[1].rect.x == 51 && rects[1].rect.width == 50);
    CHECK(rects[0].rect.height == 50 && rects[1].rect.height == 50);
    return 0;
}

int test_nested_split_down() {
    witty::SplitLayout layout(1);
    layout.split(1, witty::SplitDirection::Right, 2);
    layout.split(2, witty::SplitDirection::Down, 3);
    auto ids = layout.pane_ids();
    CHECK(ids.size() == 3 && ids[0] == 1 && ids[1] == 2 && ids[2] == 3);
    auto rects = layout.compute(kArea, 0);
    CHECK(rects[1].rect.y == 0 && rects[1].rect.height == 25);
    CHECK(rects[2].rect.y == 25 && rects[2].rect.x == rects[1].rect.x);
    return 0;
}

int test_remove_gives_space_to_sibling() {
    witty::SplitLayout layout(1);
    layout.split(1, witty::SplitDirection::Right, 2);
    CHECK(layout.remove(1));
    CHECK(!layout.contains(1) && layout.contains(2));
    auto rects = layout.compute(kArea, 1);
    CHECK(rects.size() == 1 && rects[0].rect.width == 101);
    return 0;
}

int test_cannot_remove_last_or_unknown_pane() {
    witty::SplitLayout layout(1);
    CHECK(!layout.remove(1));
    CHECK(!layout.remove(99));
    CHECK(layout.contains(1));
    return 0;
}

int test_invalid_split_throws() {
    witty::SplitLayout layout(1);
    bool unknown_threw = false;
    bool duplicate_threw = false;
    try {
        layout.split(9, witty::SplitDirection::Right, 2);
    } catch (const std::invalid_argument&) {
        unknown_threw = true;
    }
    try {
        layout.split(1, witty::SplitDirection::Right, 1);
    } catch (const std::invalid_argument&) {
        duplicate_threw = true;
    }
    CHECK(unknown_threw && duplicate_threw);
    return 0;
}

int test_tab_hit_testing() {
    float cell_width = 10.0f;
    CHECK(witty::tab_index_at(5, cell_width, 2) == 0);
    CHECK(witty::tab_index_at(145, cell_width, 2) == 1);
    CHECK(witty::tab_index_at(285, cell_width, 2) == -1);
    CHECK(witty::tab_index_at(-3, cell_width, 2) == -1);
    CHECK(witty::tab_close_hit(130, cell_width, 0) && !witty::tab_close_hit(100, cell_width, 0));
    CHECK(witty::tab_close_hit(270, cell_width, 1) && !witty::tab_close_hit(130, cell_width, 1));
    CHECK(witty::tab_bar_height_pixels(20.2f) == 21 + witty::kTabBarPaddingPixels);
    return 0;
}

}  // namespace

int main() {
    int failures = test_single_pane_fills_area() + test_split_right_divides_width_with_gap() +
                   test_nested_split_down() + test_remove_gives_space_to_sibling() +
                   test_cannot_remove_last_or_unknown_pane() + test_invalid_split_throws() +
                   test_tab_hit_testing();
    return failures == 0 ? 0 : 1;
}
