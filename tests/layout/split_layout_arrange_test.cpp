// MODULE: tests/layout/split_layout_arrange_test
// RESPONSIBILITY: Test the ready-made layouts (tall, fat, grid, horizontal, vertical).
// DEPENDS ON: layout/split_layout.h
// EXPOSES: main
#include <stdexcept>
#include <vector>

#include "check.h"
#include "layout/split_layout.h"

namespace {

// Four panes 1..4 in a layout built by splitting right.
witty::SplitLayout layout_of(int count) {
    witty::SplitLayout layout(1);
    for (int id = 2; id <= count; ++id) {
        layout.split(id - 1, witty::SplitDirection::Right, id);
    }
    return layout;
}

const witty::Rect kArea{0, 0, 1000, 600};

const witty::Rect& rect_of(const std::vector<witty::PaneRect>& rects, int pane_id) {
    for (const witty::PaneRect& placed : rects) {
        if (placed.pane_id == pane_id) {
            return placed.rect;
        }
    }
    return kArea;
}

int test_tall_puts_the_first_pane_left_and_stacks_the_rest() {
    witty::SplitLayout layout = layout_of(3);
    layout.arrange(witty::LayoutKind::Tall);
    std::vector<witty::PaneRect> rects = layout.compute(kArea, 0);
    CHECK(rect_of(rects, 1).width == 500 && rect_of(rects, 1).height == 600);
    CHECK(rect_of(rects, 2).x == 500 && rect_of(rects, 2).height == 300);
    CHECK(rect_of(rects, 3).x == 500 && rect_of(rects, 3).y == 300);
    return 0;
}

int test_fat_puts_the_first_pane_on_top() {
    witty::SplitLayout layout = layout_of(3);
    layout.arrange(witty::LayoutKind::Fat);
    std::vector<witty::PaneRect> rects = layout.compute(kArea, 0);
    CHECK(rect_of(rects, 1).width == 1000 && rect_of(rects, 1).height == 300);
    CHECK(rect_of(rects, 2).y == 300 && rect_of(rects, 2).width == 500);
    CHECK(rect_of(rects, 3).x == 500 && rect_of(rects, 3).y == 300);
    return 0;
}

int test_horizontal_and_vertical_give_equal_shares() {
    witty::SplitLayout layout = layout_of(4);
    layout.arrange(witty::LayoutKind::Horizontal);
    std::vector<witty::PaneRect> rects = layout.compute(kArea, 0);
    for (int id = 1; id <= 4; ++id) {
        CHECK(rect_of(rects, id).width == 250 && rect_of(rects, id).x == 250 * (id - 1));
    }
    layout.arrange(witty::LayoutKind::Vertical);
    rects = layout.compute(kArea, 0);
    for (int id = 1; id <= 4; ++id) {
        CHECK(rect_of(rects, id).height == 150 && rect_of(rects, id).y == 150 * (id - 1));
    }
    return 0;
}

int test_grid_fills_rows_in_order() {
    witty::SplitLayout layout = layout_of(5);
    layout.arrange(witty::LayoutKind::Grid);  // 3 columns: rows of 3 and 2
    std::vector<witty::PaneRect> rects = layout.compute(kArea, 0);
    CHECK(rect_of(rects, 1).y == 0 && rect_of(rects, 3).y == 0 && rect_of(rects, 3).x > rect_of(rects, 2).x);
    CHECK(rect_of(rects, 4).y == 300 && rect_of(rects, 5).y == 300);
    CHECK(rect_of(rects, 4).width == 500);
    return 0;
}

int test_ids_and_order_are_kept_and_one_pane_is_untouched() {
    witty::SplitLayout layout = layout_of(4);
    layout.arrange(witty::LayoutKind::Grid);
    CHECK((layout.pane_ids() == std::vector<int>{1, 2, 3, 4}));
    witty::SplitLayout single(7);
    single.arrange(witty::LayoutKind::Tall);
    CHECK((single.pane_ids() == std::vector<int>{7}));
    return 0;
}

int test_from_shape_rebuilds_what_shape_reads() {
    witty::SplitLayout layout = layout_of(4);
    layout.arrange(witty::LayoutKind::Grid);
    layout.resize(1, witty::SplitDirection::Right, 0.2f);
    witty::SplitLayout copy = witty::SplitLayout::from_shape(layout.shape());
    std::vector<witty::PaneRect> original = layout.compute(kArea, 6);
    std::vector<witty::PaneRect> rebuilt = copy.compute(kArea, 6);
    CHECK(original.size() == rebuilt.size());
    for (size_t index = 0; index < original.size(); ++index) {
        CHECK(original[index].pane_id == rebuilt[index].pane_id && original[index].rect.x == rebuilt[index].rect.x &&
              original[index].rect.width == rebuilt[index].rect.width);
    }
    return 0;
}

int test_from_shape_refuses_bad_shapes_and_clamps_shares() {
    witty::LayoutShape duplicate;
    duplicate.parts.resize(2);
    duplicate.parts[0].pane_id = 3;
    duplicate.parts[1].pane_id = 3;
    bool threw = false;
    try {
        witty::SplitLayout::from_shape(duplicate);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
    witty::LayoutShape three_parts;
    three_parts.parts.resize(3);
    threw = false;
    try {
        witty::SplitLayout::from_shape(three_parts);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
    witty::LayoutShape extreme;
    extreme.ratio = 5.0f;
    extreme.parts.resize(2);
    extreme.parts[0].pane_id = 1;
    extreme.parts[1].pane_id = 2;
    CHECK(witty::SplitLayout::from_shape(extreme).shape().ratio == 0.9f);
    return 0;
}

int test_next_layout_cycles_through_all_kinds() {
    witty::LayoutKind kind = witty::LayoutKind::Tall;
    for (int step = 0; step < 5; ++step) {
        kind = witty::next_layout_kind(kind);
    }
    CHECK(kind == witty::LayoutKind::Tall);
    CHECK(witty::next_layout_kind(witty::LayoutKind::Vertical) == witty::LayoutKind::Tall);
    return 0;
}

}  // namespace

int main() {
    int failures = test_tall_puts_the_first_pane_left_and_stacks_the_rest() + test_fat_puts_the_first_pane_on_top() +
                   test_horizontal_and_vertical_give_equal_shares() + test_grid_fills_rows_in_order() +
                   test_ids_and_order_are_kept_and_one_pane_is_untouched() + test_next_layout_cycles_through_all_kinds() +
                   test_from_shape_rebuilds_what_shape_reads() + test_from_shape_refuses_bad_shapes_and_clamps_shares();
    return failures == 0 ? 0 : 1;
}
