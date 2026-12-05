// MODULE: tests/vt/selection_test
// RESPONSIBILITY: Test stream selection membership and line shifting.
// DEPENDS ON: vt/selection.h
// EXPOSES: main
#include "check.h"
#include "vt/selection.h"

namespace {

int test_click_without_drag_is_not_active() {
    witty::Selection selection;
    CHECK(!selection.active());
    selection.start({2, 3});
    selection.extend({2, 3});
    CHECK(!selection.active());
    CHECK(!selection.contains(2, 3));
    return 0;
}

int test_stream_contains_inclusive_ends() {
    witty::Selection selection;
    selection.start({1, 4});
    selection.extend({3, 2});
    CHECK(selection.active());
    CHECK(!selection.contains(1, 3));
    CHECK(selection.contains(1, 4));
    CHECK(selection.contains(1, 99));
    CHECK(selection.contains(2, 0));
    CHECK(selection.contains(3, 2));
    CHECK(!selection.contains(3, 3));
    return 0;
}

int test_backward_drag_orders_end_points() {
    witty::Selection selection;
    selection.start({5, 5});
    selection.extend({2, 1});
    CHECK(selection.first().line == 2 && selection.first().column == 1);
    CHECK(selection.last().line == 5 && selection.last().column == 5);
    return 0;
}

int test_shift_lines_moves_or_clears() {
    witty::Selection selection;
    selection.start({4, 0});
    selection.extend({6, 0});
    selection.shift_lines(-2);
    CHECK(selection.first().line == 2 && selection.last().line == 4);
    selection.shift_lines(-3);
    CHECK(!selection.active());
    return 0;
}

int test_clear() {
    witty::Selection selection;
    selection.start({0, 0});
    selection.extend({0, 5});
    selection.clear();
    CHECK(!selection.active());
    return 0;
}

int test_rectangle_contains_only_the_block() {
    witty::Selection selection;
    selection.start({1, 5}, true);
    selection.extend({3, 2});
    CHECK(selection.active() && selection.rectangular());
    CHECK(selection.contains(2, 3) && selection.contains(1, 2) && selection.contains(3, 5));
    CHECK(!selection.contains(2, 1) && !selection.contains(2, 6) && !selection.contains(4, 3));
    CHECK(selection.top_left().line == 1 && selection.top_left().column == 2);
    CHECK(selection.bottom_right().line == 3 && selection.bottom_right().column == 5);
    return 0;
}

int test_select_range_is_active_even_for_one_cell() {
    witty::Selection selection;
    selection.select_range({2, 4}, {2, 4});
    CHECK(selection.active() && selection.contains(2, 4) && !selection.rectangular());
    selection.start({0, 0});  // a new click drops the forced state
    CHECK(!selection.active());
    return 0;
}

}  // namespace

int main() {
    int failures = test_click_without_drag_is_not_active() + test_stream_contains_inclusive_ends() +
                   test_backward_drag_orders_end_points() + test_shift_lines_moves_or_clears() +
                   test_clear() + test_rectangle_contains_only_the_block() +
                   test_select_range_is_active_even_for_one_cell();
    return failures == 0 ? 0 : 1;
}
