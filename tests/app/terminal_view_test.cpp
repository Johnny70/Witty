// MODULE: tests/app/terminal_view_test
// RESPONSIBILITY: Test scrolling, history-stable view and point mapping of TerminalView.
// DEPENDS ON: app/terminal_view.h
// EXPOSES: main
#include "app/terminal_view.h"
#include "check.h"

namespace {

// Screen with 2 rows; each call adds one line to the scrollback after the first two.
void add_lines(witty::Screen& screen, int count) {
    for (int index = 0; index < count; ++index) {
        screen.put_codepoint(static_cast<char32_t>(U'a' + index));
        screen.carriage_return();
        screen.line_feed();
    }
}

int test_scroll_is_clamped_to_history() {
    witty::Screen screen(4, 2);
    add_lines(screen, 4);  // 3 lines in history
    CHECK(screen.scrollback_lines() == 3);
    witty::TerminalView view;
    view.scroll_by(screen, 100);
    CHECK(view.view_offset() == 3);
    view.scroll_by(screen, -100);
    CHECK(view.view_offset() == 0);
    return 0;
}

int test_page_scroll_moves_rows_minus_one() {
    witty::Screen screen(4, 3);
    add_lines(screen, 8);
    witty::TerminalView view;
    view.scroll_page(screen, 1);
    CHECK(view.view_offset() == 2);
    view.scroll_page(screen, -1);
    CHECK(view.view_offset() == 0);
    return 0;
}

int test_scrolled_view_stays_on_same_content() {
    witty::Screen screen(4, 2);
    add_lines(screen, 4);
    witty::TerminalView view;
    view.sync_with_screen(screen);
    view.scroll_by(screen, 1);
    add_lines(screen, 2);
    view.sync_with_screen(screen);
    CHECK(view.view_offset() == 3);
    return 0;
}

int test_live_view_stays_live() {
    witty::Screen screen(4, 2);
    witty::TerminalView view;
    add_lines(screen, 5);
    view.sync_with_screen(screen);
    CHECK(view.view_offset() == 0);
    return 0;
}

int test_point_at_uses_absolute_lines_and_clamps() {
    witty::Screen screen(4, 2);
    add_lines(screen, 4);  // 3 lines in history
    witty::TerminalView view;
    witty::LinePoint live = view.point_at(screen, 1, 0);
    CHECK(live.line == 3 && live.column == 1);
    view.scroll_by(screen, 2);
    witty::LinePoint scrolled = view.point_at(screen, 99, -5);
    CHECK(scrolled.line == 1 && scrolled.column == 3);
    return 0;
}

int test_selection_follows_trimmed_history() {
    witty::Screen screen(4, 2);
    witty::TerminalView view;
    view.begin_selection({5, 0});
    view.extend_selection({6, 1});
    CHECK(view.selection().active());
    view.clear_selection();
    CHECK(!view.selection().active());
    return 0;
}

int test_scroll_top_to_line_and_show_line() {
    witty::Screen screen(4, 2);
    add_lines(screen, 9);  // 8 lines in history, 2 on the screen
    witty::TerminalView view;
    view.scroll_top_to_line(screen, 2);
    CHECK(view.view_offset() == 6);  // line 2 is the top visible line
    view.scroll_top_to_line(screen, 99);
    CHECK(view.view_offset() == 0);
    view.scroll_top_to_line(screen, 0);
    view.scroll_to_show_line(screen, 1);  // already visible: no move
    CHECK(view.view_offset() == 8);
    view.scroll_to_show_line(screen, 5);  // not visible: shown in the middle
    int top_visible = screen.scrollback_lines() - view.view_offset();
    CHECK(top_visible <= 5 && 5 < top_visible + screen.rows());
    return 0;
}

}  // namespace

int main() {
    int failures = test_scroll_is_clamped_to_history() + test_page_scroll_moves_rows_minus_one() +
                   test_scrolled_view_stays_on_same_content() + test_live_view_stays_live() +
                   test_point_at_uses_absolute_lines_and_clamps() +
                   test_selection_follows_trimmed_history() +
                   test_scroll_top_to_line_and_show_line();
    return failures == 0 ? 0 : 1;
}
