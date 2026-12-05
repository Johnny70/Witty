// MODULE: tests/vt/screen_wide_test
// RESPONSIBILITY: Test wide and combining characters in Screen, selection text and cell text.
// DEPENDS ON: vt/screen.h, vt/parser.h, vt/cell_text.h, vt/selection_text.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/cell_text.h"
#include "vt/parser.h"
#include "vt/screen.h"
#include "vt/selection_text.h"

namespace {

struct Terminal {
    witty::Screen screen{6, 3};
    witty::Parser parser{screen, [](const std::string&) {}};
};

int test_wide_character_takes_two_cells() {
    Terminal terminal;
    terminal.parser.feed("a\xE4\xB8\xAD" "b");  // a, U+4E2D, b
    const witty::Screen& screen = terminal.screen;
    CHECK(screen.cell_at(0, 0).codepoint == U'a' && !screen.cell_at(0, 0).wide);
    CHECK(screen.cell_at(1, 0).codepoint == 0x4E2D && screen.cell_at(1, 0).wide);
    CHECK(screen.cell_at(2, 0).continuation && !screen.cell_at(2, 0).wide);
    CHECK(screen.cell_at(3, 0).codepoint == U'b');
    CHECK(screen.cursor_column() == 4);
    return 0;
}

int test_wide_character_keeps_style_and_link_in_both_cells() {
    Terminal terminal;
    terminal.parser.feed("\x1b[31m\x1b]8;;https://a.test\x07\xE4\xB8\xAD");
    const witty::Screen& screen = terminal.screen;
    CHECK(screen.cell_at(1, 0).style == screen.cell_at(0, 0).style);
    CHECK(!screen.cell_at(1, 0).style.foreground.is_default);
    CHECK(screen.cell_at(1, 0).hyperlink == screen.cell_at(0, 0).hyperlink);
    CHECK(screen.cell_at(0, 0).hyperlink != 0);
    return 0;
}

int test_wide_character_wraps_when_one_cell_is_left() {
    Terminal terminal;
    terminal.parser.feed("abcde\xE4\xB8\xAD");  // 5 narrow, then a wide one: needs two cells
    const witty::Screen& screen = terminal.screen;
    CHECK(screen.cell_at(5, 0).codepoint == U' ' && !screen.cell_at(5, 0).wide);
    CHECK(screen.cell_at(0, 1).wide && screen.cell_at(0, 1).codepoint == 0x4E2D);
    CHECK(screen.cursor_row() == 1 && screen.cursor_column() == 2);
    return 0;
}

int test_wide_character_at_line_end_sets_pending_wrap() {
    Terminal terminal;
    terminal.parser.feed("abcd\xE4\xB8\xAD" "x");
    const witty::Screen& screen = terminal.screen;
    CHECK(screen.cell_at(4, 0).wide && screen.cell_at(5, 0).continuation);
    CHECK(screen.cell_at(0, 1).codepoint == U'x');
    return 0;
}

int test_wide_character_without_autowrap_and_no_room_is_dropped() {
    Terminal terminal;
    terminal.parser.feed("\x1b[?7labcde\xE4\xB8\xAD");
    CHECK(terminal.screen.cell_at(5, 0).codepoint == U' ');
    CHECK(terminal.screen.cursor_column() == 5);
    return 0;
}

int test_overwriting_half_of_a_wide_character_blanks_the_other_half() {
    Terminal terminal;
    terminal.parser.feed("\xE4\xB8\xAD\x1b[1;2Hx");  // write over the second half
    const witty::Screen& screen = terminal.screen;
    CHECK(screen.cell_at(0, 0).codepoint == U' ' && !screen.cell_at(0, 0).wide);
    CHECK(screen.cell_at(1, 0).codepoint == U'x' && !screen.cell_at(1, 0).continuation);
    terminal.parser.feed("\x1b[1;1H\xE4\xB8\xAD\x1b[1;1Hy");  // write over the first half
    CHECK(screen.cell_at(0, 0).codepoint == U'y' && !screen.cell_at(0, 0).wide);
    CHECK(!screen.cell_at(1, 0).continuation && screen.cell_at(1, 0).codepoint == U' ');
    return 0;
}

int test_erasing_half_of_a_wide_character_blanks_the_other_half() {
    Terminal terminal;
    terminal.parser.feed("\xE4\xB8\xAD\x1b[1;2H\x1b[0K");  // erase from the second half to the line end
    const witty::Screen& screen = terminal.screen;
    CHECK(!screen.cell_at(0, 0).wide && !screen.cell_at(1, 0).continuation);
    terminal.parser.feed("\x1b[2J\x1b[1;1Hab\xE4\xB8\xAD\x1b[1;3H\x1b[1K");  // erase up to the first half
    CHECK(!screen.cell_at(2, 0).wide && !screen.cell_at(3, 0).continuation);
    return 0;
}

int test_combining_mark_joins_previous_character() {
    Terminal terminal;
    terminal.parser.feed("e\xCC\x81" "x");  // e + combining acute, then x
    const witty::Screen& screen = terminal.screen;
    CHECK(screen.cell_at(0, 0).codepoint == U'e' && screen.cell_at(0, 0).combining[0] == 0x0301);
    CHECK(screen.cell_at(1, 0).codepoint == U'x' && screen.cell_at(1, 0).combining[0] == 0);
    CHECK(screen.cursor_column() == 2);
    return 0;
}

int test_combining_mark_after_wide_character_and_at_line_end() {
    Terminal terminal;
    terminal.parser.feed("\xE4\xB8\xAD\xCC\x81");
    CHECK(terminal.screen.cell_at(0, 0).combining[0] == 0x0301);
    CHECK(terminal.screen.cell_at(1, 0).continuation);
    Terminal at_end;
    at_end.parser.feed("abcde" "f\xCC\x81");  // pending wrap: the mark belongs to f
    CHECK(at_end.screen.cell_at(5, 0).combining[0] == 0x0301);
    CHECK(at_end.screen.cursor_row() == 0);
    return 0;
}

int test_combining_marks_are_limited_and_leading_marks_ignored() {
    Terminal terminal;
    terminal.parser.feed("\xCC\x81" "a\xCC\x81\xCC\x82\xCC\x83");
    const witty::Screen& screen = terminal.screen;
    CHECK(screen.cell_at(0, 0).codepoint == U'a');  // the leading mark had nothing to join and was dropped
    CHECK(screen.cell_at(0, 0).combining[0] == 0x0301 && screen.cell_at(0, 0).combining[1] == 0x0302);
    return 0;
}

int test_zero_width_joiner_and_variation_selector_do_not_move_the_cursor() {
    Terminal terminal;
    terminal.parser.feed("a\xE2\x80\x8D\xEF\xB8\x8F" "b");
    CHECK(terminal.screen.cursor_column() == 2);
    CHECK(terminal.screen.cell_at(1, 0).codepoint == U'b');
    return 0;
}

int test_cell_text_and_selection_write_a_wide_character_once() {
    Terminal terminal;
    terminal.parser.feed("a\xE4\xB8\xAD" "e\xCC\x81");
    std::string text;
    for (int column = 0; column < 5; ++column) {
        witty::append_cell_text(text, terminal.screen.cell_at(column, 0));
    }
    CHECK(text == "a\xE4\xB8\xAD" "e\xCC\x81 ");
    witty::Selection selection;
    selection.start({0, 0});
    selection.extend({0, 5});
    CHECK(witty::selected_text(terminal.screen, selection) == "a\xE4\xB8\xAD" "e\xCC\x81");
    return 0;
}

}  // namespace

int main() {
    int failures = test_wide_character_takes_two_cells() +
                   test_wide_character_keeps_style_and_link_in_both_cells() +
                   test_wide_character_wraps_when_one_cell_is_left() +
                   test_wide_character_at_line_end_sets_pending_wrap() +
                   test_wide_character_without_autowrap_and_no_room_is_dropped() +
                   test_overwriting_half_of_a_wide_character_blanks_the_other_half() +
                   test_erasing_half_of_a_wide_character_blanks_the_other_half() +
                   test_combining_mark_joins_previous_character() +
                   test_combining_mark_after_wide_character_and_at_line_end() +
                   test_combining_marks_are_limited_and_leading_marks_ignored() +
                   test_zero_width_joiner_and_variation_selector_do_not_move_the_cursor() +
                   test_cell_text_and_selection_write_a_wide_character_once();
    return failures == 0 ? 0 : 1;
}
