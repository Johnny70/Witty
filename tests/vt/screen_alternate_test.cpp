// MODULE: tests/vt/screen_alternate_test
// RESPONSIBILITY: Test the alternate screen on Screen and its private modes 47, 1047, 1048, 1049.
// DEPENDS ON: vt/screen.h, vt/csi_dispatch.h
// EXPOSES: main
#include <string>
#include <vector>

#include "check.h"
#include "vt/csi_dispatch.h"
#include "vt/screen.h"

namespace {

void put_text(witty::Screen& screen, const char* text) {
    for (const char* character = text; *character != '\0'; ++character) {
        screen.put_codepoint(static_cast<char32_t>(*character));
    }
}

void set_private_mode(witty::Screen& screen, int mode, bool enable) {
    witty::CsiSequence sequence;
    sequence.final_byte = enable ? 'h' : 'l';
    sequence.params = {mode};
    sequence.private_marker = '?';
    witty::dispatch_csi(screen, sequence, [](const std::string&) {});
}

int test_enter_shows_blank_grid_and_leave_restores_primary() {
    witty::Screen screen(5, 2);
    put_text(screen, "abc");
    screen.enter_alternate_screen();
    CHECK(screen.alternate_screen_active());
    CHECK(screen.cell_at(0, 0).codepoint == U' ');
    put_text(screen, "xy");
    screen.leave_alternate_screen();
    CHECK(!screen.alternate_screen_active());
    CHECK(screen.cell_at(0, 0).codepoint == U'a');
    CHECK(screen.cell_at(2, 0).codepoint == U'c');
    CHECK(screen.cell_at(3, 0).codepoint == U' ');
    return 0;
}

int test_entering_twice_keeps_the_primary_grid() {
    witty::Screen screen(5, 2);
    put_text(screen, "abc");
    screen.enter_alternate_screen();
    screen.enter_alternate_screen();
    screen.leave_alternate_screen();
    CHECK(screen.cell_at(0, 0).codepoint == U'a');
    return 0;
}

int test_leaving_without_entering_changes_nothing() {
    witty::Screen screen(5, 2);
    put_text(screen, "abc");
    screen.leave_alternate_screen();
    CHECK(screen.cell_at(0, 0).codepoint == U'a');
    return 0;
}

int test_alternate_screen_does_not_feed_scrollback() {
    witty::Screen screen(3, 2);
    for (int index = 0; index < 3; ++index) {
        screen.carriage_return();
        screen.line_feed();
    }
    int history = screen.scrollback_lines();
    std::int64_t pushed = screen.scrollback_pushed_total();
    CHECK(history > 0);
    screen.enter_alternate_screen();
    CHECK(screen.scrollback_lines() == 0);
    for (int index = 0; index < 5; ++index) {
        screen.carriage_return();
        screen.line_feed();
    }
    CHECK(screen.scrollback_pushed_total() == pushed);
    screen.leave_alternate_screen();
    CHECK(screen.scrollback_lines() == history);
    return 0;
}

int test_scroll_region_is_reset_on_switch() {
    witty::Screen screen(3, 4);
    CHECK(screen.set_scroll_region(1, 2));
    screen.enter_alternate_screen();
    screen.move_cursor_to(3, 0);
    screen.line_feed();
    CHECK(screen.cursor_row() == 3);
    screen.move_cursor_to(0, 0);
    put_text(screen, "a");
    screen.move_cursor_to(3, 0);
    screen.scroll_up(1);
    CHECK(screen.cell_at(0, 0).codepoint == U' ');
    return 0;
}

int test_resize_while_alternate_resizes_primary_too() {
    witty::Screen screen(5, 3);
    put_text(screen, "abcde");
    screen.enter_alternate_screen();
    screen.resize(8, 4);
    screen.leave_alternate_screen();
    CHECK(screen.columns() == 8 && screen.rows() == 4);
    CHECK(screen.cell_at(4, 0).codepoint == U'e');
    CHECK(screen.cell_at(5, 0).codepoint == U' ');
    screen.enter_alternate_screen();
    screen.resize(2, 2);
    screen.leave_alternate_screen();
    CHECK(screen.cell_at(1, 0).codepoint == U'b');
    return 0;
}

int test_mode_1049_saves_and_restores_cursor() {
    witty::Screen screen(10, 5);
    put_text(screen, "abc");
    screen.move_cursor_to(2, 4);
    set_private_mode(screen, 1049, true);
    CHECK(screen.alternate_screen_active());
    screen.move_cursor_to(0, 0);
    put_text(screen, "zz");
    set_private_mode(screen, 1049, false);
    CHECK(!screen.alternate_screen_active());
    CHECK(screen.cursor_row() == 2 && screen.cursor_column() == 4);
    CHECK(screen.cell_at(0, 0).codepoint == U'a');
    return 0;
}

int test_modes_47_and_1047_switch_without_moving_cursor() {
    for (int mode : {47, 1047}) {
        witty::Screen screen(10, 5);
        put_text(screen, "abc");
        set_private_mode(screen, mode, true);
        CHECK(screen.alternate_screen_active());
        CHECK(screen.cursor_column() == 3);
        put_text(screen, "z");
        set_private_mode(screen, mode, false);
        CHECK(!screen.alternate_screen_active());
        CHECK(screen.cursor_column() == 4);
        CHECK(screen.cell_at(2, 0).codepoint == U'c');
    }
    return 0;
}

int test_mode_1048_saves_and_restores_cursor_only() {
    witty::Screen screen(10, 5);
    screen.move_cursor_to(1, 2);
    set_private_mode(screen, 1048, true);
    screen.move_cursor_to(4, 9);
    set_private_mode(screen, 1048, false);
    CHECK(screen.cursor_row() == 1 && screen.cursor_column() == 2);
    CHECK(!screen.alternate_screen_active());
    return 0;
}

}  // namespace

int main() {
    int failures = test_enter_shows_blank_grid_and_leave_restores_primary() +
                   test_entering_twice_keeps_the_primary_grid() +
                   test_leaving_without_entering_changes_nothing() +
                   test_alternate_screen_does_not_feed_scrollback() +
                   test_scroll_region_is_reset_on_switch() +
                   test_resize_while_alternate_resizes_primary_too() +
                   test_mode_1049_saves_and_restores_cursor() +
                   test_modes_47_and_1047_switch_without_moving_cursor() +
                   test_mode_1048_saves_and_restores_cursor_only();
    return failures == 0 ? 0 : 1;
}
