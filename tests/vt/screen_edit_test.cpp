// MODULE: tests/vt/screen_edit_test
// RESPONSIBILITY: Test Screen erase, insert, delete and scroll-region operations.
// DEPENDS ON: vt/screen.h
// EXPOSES: main
#include "check.h"
#include "vt/screen.h"

namespace {

// Fills row `row` with the given text starting at column 0.
void write_row(witty::Screen& screen, int row, const char* text) {
    screen.move_cursor_to(row, 0);
    for (const char* character = text; *character != '\0'; ++character) {
        screen.put_codepoint(static_cast<char32_t>(*character));
    }
}

int test_erase_line_modes() {
    witty::Screen screen(5, 1);
    write_row(screen, 0, "abcde");
    screen.move_cursor_to(0, 2);
    screen.erase_line(0);
    CHECK(screen.cell_at(1, 0).codepoint == U'b' && screen.cell_at(2, 0).codepoint == U' ');
    write_row(screen, 0, "abcde");
    screen.move_cursor_to(0, 2);
    screen.erase_line(1);
    CHECK(screen.cell_at(2, 0).codepoint == U' ' && screen.cell_at(3, 0).codepoint == U'd');
    screen.erase_line(2);
    CHECK(screen.cell_at(3, 0).codepoint == U' ');
    return 0;
}

int test_erase_display_modes() {
    witty::Screen screen(2, 3);
    write_row(screen, 0, "ab");
    write_row(screen, 1, "cd");
    write_row(screen, 2, "ef");
    screen.move_cursor_to(1, 1);
    screen.erase_display(0);
    CHECK(screen.cell_at(0, 1).codepoint == U'c' && screen.cell_at(1, 1).codepoint == U' ');
    CHECK(screen.cell_at(0, 2).codepoint == U' ');
    screen.erase_display(2);
    CHECK(screen.cell_at(0, 0).codepoint == U' ');
    return 0;
}

int test_insert_and_delete_characters() {
    witty::Screen screen(5, 1);
    write_row(screen, 0, "abcde");
    screen.move_cursor_to(0, 1);
    screen.insert_characters(2);
    CHECK(screen.cell_at(1, 0).codepoint == U' ' && screen.cell_at(3, 0).codepoint == U'b');
    write_row(screen, 0, "abcde");
    screen.move_cursor_to(0, 1);
    screen.delete_characters(2);
    CHECK(screen.cell_at(1, 0).codepoint == U'd' && screen.cell_at(4, 0).codepoint == U' ');
    return 0;
}

int test_erase_characters_stops_at_line_end() {
    witty::Screen screen(3, 1);
    write_row(screen, 0, "abc");
    screen.move_cursor_to(0, 1);
    screen.erase_characters(50);
    CHECK(screen.cell_at(0, 0).codepoint == U'a' && screen.cell_at(2, 0).codepoint == U' ');
    return 0;
}

int test_insert_and_delete_lines() {
    witty::Screen screen(1, 3);
    write_row(screen, 0, "a");
    write_row(screen, 1, "b");
    write_row(screen, 2, "c");
    screen.move_cursor_to(1, 0);
    screen.insert_lines(1);
    CHECK(screen.cell_at(0, 1).codepoint == U' ' && screen.cell_at(0, 2).codepoint == U'b');
    screen.delete_lines(1);
    CHECK(screen.cell_at(0, 1).codepoint == U'b' && screen.cell_at(0, 2).codepoint == U' ');
    return 0;
}

int test_scroll_region_limits_scrolling() {
    witty::Screen screen(1, 4);
    write_row(screen, 0, "a");
    write_row(screen, 1, "b");
    write_row(screen, 2, "c");
    write_row(screen, 3, "d");
    CHECK(screen.set_scroll_region(1, 2));
    screen.scroll_up(1);
    CHECK(screen.cell_at(0, 0).codepoint == U'a');
    CHECK(screen.cell_at(0, 1).codepoint == U'c');
    CHECK(screen.cell_at(0, 2).codepoint == U' ');
    CHECK(screen.cell_at(0, 3).codepoint == U'd');
    return 0;
}

int test_invalid_scroll_region_rejected() {
    witty::Screen screen(1, 4);
    CHECK(!screen.set_scroll_region(2, 2));
    CHECK(!screen.set_scroll_region(0, 4));
    CHECK(!screen.set_scroll_region(-1, 2));
    return 0;
}

}  // namespace

int main() {
    int failures = test_erase_line_modes() + test_erase_display_modes() +
                   test_insert_and_delete_characters() +
                   test_erase_characters_stops_at_line_end() + test_insert_and_delete_lines() +
                   test_scroll_region_limits_scrolling() + test_invalid_scroll_region_rejected();
    return failures == 0 ? 0 : 1;
}
