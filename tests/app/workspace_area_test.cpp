// MODULE: tests/app/workspace_area_test
// RESPONSIBILITY: Test the pane area inside the window with and without padding.
// DEPENDS ON: app/workspace_area.h
// EXPOSES: main
#include "app/workspace_area.h"
#include "check.h"

namespace {

int test_no_padding_fills_the_window_below_the_tab_bar() {
    witty::Rect area = witty::workspace_area(800, 600, 30, 0);
    CHECK(area.x == 0 && area.y == 30 && area.width == 800 && area.height == 570);
    return 0;
}

int test_padding_shrinks_every_side() {
    witty::Rect area = witty::workspace_area(800, 600, 30, 10);
    CHECK(area.x == 10 && area.y == 40 && area.width == 780 && area.height == 550);
    return 0;
}

int test_tiny_window_keeps_one_pixel() {
    witty::Rect area = witty::workspace_area(10, 20, 30, 50);
    CHECK(area.width == 1 && area.height == 1);
    return 0;
}

int test_border_is_a_share_of_the_shorter_side() {
    CHECK(witty::border_padding(0.0f, 800, 600) == 0);
    CHECK(witty::border_padding(0.1f, 800, 600) == 60);
    CHECK(witty::border_padding(0.1f, 400, 900) == 40);
    return 0;
}

}  // namespace

int main() {
    int failures = test_no_padding_fills_the_window_below_the_tab_bar() + test_padding_shrinks_every_side() +
                   test_tiny_window_keeps_one_pixel() + test_border_is_a_share_of_the_shorter_side();
    return failures == 0 ? 0 : 1;
}
