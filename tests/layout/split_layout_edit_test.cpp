// MODULE: tests/layout/split_layout_edit_test
// RESPONSIBILITY: Test resizing, dividers and swapping of SplitLayout.
// DEPENDS ON: layout/split_layout.h
// EXPOSES: main
#include "check.h"
#include "layout/split_layout.h"

namespace {

const witty::Rect kArea = {0, 0, 101, 50};

int test_resize_makes_pane_wider() {
    witty::SplitLayout layout(1);
    layout.split(1, witty::SplitDirection::Right, 2);
    CHECK(layout.resize(1, witty::SplitDirection::Right, 0.2f));
    auto rects = layout.compute(kArea, 1);
    CHECK(rects[0].rect.width == 70);
    CHECK(rects[1].rect.x == 71 && rects[1].rect.width == 30);
    return 0;
}

int test_resize_second_pane_moves_divider_the_other_way() {
    witty::SplitLayout layout(1);
    layout.split(1, witty::SplitDirection::Right, 2);
    CHECK(layout.resize(2, witty::SplitDirection::Right, 0.2f));
    auto rects = layout.compute(kArea, 1);
    CHECK(rects[0].rect.width == 30);
    return 0;
}

int test_resize_is_clamped() {
    witty::SplitLayout layout(1);
    layout.split(1, witty::SplitDirection::Right, 2);
    CHECK(layout.resize(1, witty::SplitDirection::Right, 5.0f));
    auto rects = layout.compute(kArea, 1);
    CHECK(rects[0].rect.width == 90);
    return 0;
}

int test_resize_without_split_on_that_axis_fails() {
    witty::SplitLayout layout(1);
    layout.split(1, witty::SplitDirection::Right, 2);
    CHECK(!layout.resize(1, witty::SplitDirection::Down, 0.1f));
    CHECK(!layout.resize(99, witty::SplitDirection::Right, 0.1f));
    return 0;
}

int test_resize_uses_nearest_split_of_axis() {
    witty::SplitLayout layout(1);
    layout.split(1, witty::SplitDirection::Right, 2);
    layout.split(2, witty::SplitDirection::Down, 3);
    CHECK(layout.resize(3, witty::SplitDirection::Down, 0.2f));
    auto rects = layout.compute(kArea, 1);
    CHECK(rects[0].rect.width == 50);
    CHECK(rects[1].rect.height == 14);
    CHECK(rects[2].rect.height == 35);
    return 0;
}

int test_dividers_and_drag() {
    witty::SplitLayout layout(1);
    layout.split(1, witty::SplitDirection::Right, 2);
    layout.split(2, witty::SplitDirection::Down, 3);
    auto dividers = layout.dividers(kArea, 1);
    CHECK(dividers.size() == 2);
    CHECK(dividers[0].direction == witty::SplitDirection::Right);
    CHECK(dividers[0].strip.x == 50 && dividers[0].strip.width == 1 && dividers[0].strip.height == 50);
    CHECK(dividers[1].direction == witty::SplitDirection::Down);
    CHECK(dividers[1].strip.x == 51 && dividers[1].strip.y == 24 && dividers[1].strip.width == 50);
    CHECK(layout.set_divider_share(dividers[0].id, 0.3f));
    auto rects = layout.compute(kArea, 1);
    CHECK(rects[0].rect.width == 30);
    CHECK(!layout.set_divider_share(7, 0.3f));
    return 0;
}

int test_swap_panes() {
    witty::SplitLayout layout(1);
    layout.split(1, witty::SplitDirection::Right, 2);
    CHECK(layout.swap_panes(1, 2));
    auto rects = layout.compute(kArea, 1);
    CHECK(rects[0].pane_id == 2 && rects[1].pane_id == 1);
    CHECK(!layout.swap_panes(1, 1));
    CHECK(!layout.swap_panes(1, 9));
    return 0;
}

int test_shape_describes_the_tree() {
    witty::SplitLayout layout(1);
    witty::LayoutShape single = layout.shape();
    CHECK(single.parts.empty() && single.pane_id == 1);
    layout.split(1, witty::SplitDirection::Right, 2);
    layout.split(2, witty::SplitDirection::Down, 3);
    layout.resize(1, witty::SplitDirection::Right, 0.2f);
    witty::LayoutShape shape = layout.shape();
    CHECK(shape.parts.size() == 2 && shape.direction == witty::SplitDirection::Right);
    CHECK(shape.ratio > 0.69f && shape.ratio < 0.71f);
    CHECK(shape.parts[0].pane_id == 1 && shape.parts[0].parts.empty());
    CHECK(shape.parts[1].direction == witty::SplitDirection::Down && shape.parts[1].parts[1].pane_id == 3);
    return 0;
}

}  // namespace

int main() {
    int failures = test_resize_makes_pane_wider() + test_resize_second_pane_moves_divider_the_other_way() +
                   test_resize_is_clamped() + test_resize_without_split_on_that_axis_fails() +
                   test_resize_uses_nearest_split_of_axis() + test_dividers_and_drag() + test_swap_panes() +
                   test_shape_describes_the_tree();
    return failures == 0 ? 0 : 1;
}
