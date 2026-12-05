// MODULE: tests/vt/screen_test
// RESPONSIBILITY: Test Screen grid, cursor movement, wrapping and scrolling on line feed.
// DEPENDS ON: vt/screen.h
// EXPOSES: main
#include <stdexcept>

#include "check.h"
#include "vt/screen.h"

namespace {

void put_text(witty::Screen& screen, const char* text) {
    for (const char* character = text; *character != '\0'; ++character) {
        screen.put_codepoint(static_cast<char32_t>(*character));
    }
}

int test_invalid_size_throws() {
    bool threw = false;
    try {
        witty::Screen screen(0, 5);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
    return 0;
}

int test_put_advances_cursor() {
    witty::Screen screen(5, 2);
    put_text(screen, "ab");
    CHECK(screen.cell_at(0, 0).codepoint == U'a');
    CHECK(screen.cell_at(1, 0).codepoint == U'b');
    CHECK(screen.cursor_column() == 2 && screen.cursor_row() == 0);
    return 0;
}

int test_wraps_to_next_line_only_on_next_character() {
    witty::Screen screen(3, 2);
    put_text(screen, "abc");
    CHECK(screen.cursor_row() == 0 && screen.cursor_column() == 2);
    put_text(screen, "d");
    CHECK(screen.cell_at(0, 1).codepoint == U'd');
    CHECK(screen.cursor_row() == 1 && screen.cursor_column() == 1);
    return 0;
}

int test_line_feed_at_bottom_scrolls() {
    witty::Screen screen(3, 2);
    put_text(screen, "a");
    screen.line_feed();
    screen.carriage_return();
    put_text(screen, "b");
    screen.line_feed();
    CHECK(screen.cell_at(0, 0).codepoint == U'b');
    CHECK(screen.cell_at(0, 1).codepoint == U' ');
    return 0;
}

int test_cursor_clamped_and_saved() {
    witty::Screen screen(4, 3);
    screen.move_cursor_to(99, 99);
    CHECK(screen.cursor_row() == 2 && screen.cursor_column() == 3);
    screen.move_cursor_to(1, 2);
    screen.save_cursor();
    screen.move_cursor_to(0, 0);
    screen.restore_cursor();
    CHECK(screen.cursor_row() == 1 && screen.cursor_column() == 2);
    return 0;
}

int test_tab_and_backspace() {
    witty::Screen screen(20, 1);
    screen.tab();
    CHECK(screen.cursor_column() == 8);
    screen.backspace();
    CHECK(screen.cursor_column() == 7);
    return 0;
}

int test_reverse_index_at_top_scrolls_down() {
    witty::Screen screen(3, 2);
    put_text(screen, "a");
    screen.move_cursor_to(0, 0);
    screen.reverse_index();
    CHECK(screen.cell_at(0, 0).codepoint == U' ');
    CHECK(screen.cell_at(0, 1).codepoint == U'a');
    return 0;
}

int test_resize_keeps_overlap() {
    witty::Screen screen(4, 2);
    put_text(screen, "abcd");
    screen.resize(2, 3);
    CHECK(screen.columns() == 2 && screen.rows() == 3);
    CHECK(screen.cell_at(1, 0).codepoint == U'b');
    CHECK(screen.cursor_column() == 1);
    return 0;
}

int test_out_of_range_cell_throws() {
    witty::Screen screen(2, 2);
    bool threw = false;
    try {
        screen.cell_at(2, 0);
    } catch (const std::out_of_range&) {
        threw = true;
    }
    CHECK(threw);
    return 0;
}

int test_scrolled_off_lines_go_to_scrollback() {
    witty::Screen screen(3, 2);
    put_text(screen, "ab");
    screen.carriage_return();
    screen.line_feed();
    put_text(screen, "cd");
    screen.carriage_return();
    screen.line_feed();
    CHECK(screen.scrollback_lines() == 1);
    CHECK(screen.scrollback_pushed_total() == 1);
    CHECK(screen.line_cell(0, 0).codepoint == U'a');
    CHECK(screen.line_cell(0, 1).codepoint == U'b');
    CHECK(screen.line_cell(1, 0).codepoint == U'c');  // first screen row follows the history
    CHECK(screen.line_cell(99, 0).codepoint == U' ');
    return 0;
}

// One digit per line, 7 lines on a 3-row screen: the screen rows are rotated inside the grid.
void write_digit_lines(witty::Screen& screen, int count) {
    for (int line = 0; line < count; ++line) {
        screen.put_codepoint(static_cast<char32_t>(U'0' + line));
        if (line + 1 < count) {
            screen.carriage_return();
            screen.line_feed();
        }
    }
}

int test_rotated_rows_read_back_in_order() {
    witty::Screen screen(2, 3);
    write_digit_lines(screen, 7);
    CHECK(screen.scrollback_lines() == 4);
    for (int line = 0; line < 7; ++line) {
        CHECK(screen.line_cell(line, 0).codepoint == static_cast<char32_t>(U'0' + line));
    }
    CHECK(screen.cell_at(0, 0).codepoint == U'4' && screen.cell_at(0, 2).codepoint == U'6');
    return 0;
}

int test_rotated_rows_survive_resize_and_alternate_screen() {
    witty::Screen screen(2, 3);
    write_digit_lines(screen, 7);
    screen.enter_alternate_screen();
    CHECK(screen.cell_at(0, 0).codepoint == U' ');
    write_digit_lines(screen, 5);  // rotates the alternate grid too
    screen.leave_alternate_screen();
    CHECK(screen.cell_at(0, 0).codepoint == U'4' && screen.cell_at(0, 1).codepoint == U'5' &&
          screen.cell_at(0, 2).codepoint == U'6');
    screen.carriage_return();
    screen.line_feed();  // rotate once more, then resize
    screen.resize(2, 2);
    CHECK(screen.line_cell(screen.scrollback_lines() + 1, 0).codepoint == U' ');
    CHECK(screen.line_cell(screen.scrollback_lines() - 1, 0).codepoint == U'6' ||
          screen.line_cell(screen.scrollback_lines(), 0).codepoint == U'6');
    return 0;
}

int test_scroll_region_below_top_does_not_feed_scrollback() {
    witty::Screen screen(3, 3);
    CHECK(screen.set_scroll_region(1, 2));
    screen.move_cursor_to(2, 0);
    screen.line_feed();
    CHECK(screen.scrollback_lines() == 0);
    return 0;
}

int test_erase_display_3_clears_scrollback() {
    witty::Screen screen(3, 2);
    for (int index = 0; index < 3; ++index) {
        screen.carriage_return();
        screen.line_feed();
    }
    CHECK(screen.scrollback_lines() > 0);
    screen.erase_display(3);
    CHECK(screen.scrollback_lines() == 0);
    return 0;
}

}  // namespace

int main() {
    int failures = test_scrolled_off_lines_go_to_scrollback() + test_rotated_rows_read_back_in_order() +
                   test_rotated_rows_survive_resize_and_alternate_screen() +
                   test_scroll_region_below_top_does_not_feed_scrollback() +
                   test_erase_display_3_clears_scrollback() + test_invalid_size_throws() + test_put_advances_cursor() +
                   test_wraps_to_next_line_only_on_next_character() +
                   test_line_feed_at_bottom_scrolls() + test_cursor_clamped_and_saved() +
                   test_tab_and_backspace() + test_reverse_index_at_top_scrolls_down() +
                   test_resize_keeps_overlap() + test_out_of_range_cell_throws();
    return failures == 0 ? 0 : 1;
}
