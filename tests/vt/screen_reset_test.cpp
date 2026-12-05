// MODULE: tests/vt/screen_reset_test
// RESPONSIBILITY: Test ESC c (full reset), ESC = / ESC > and DECSCUSR through the parser.
// DEPENDS ON: vt/parser.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/parser.h"

namespace {

int test_full_reset_restores_everything_but_scrollback() {
    witty::Screen screen(10, 3);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("1\r\n2\r\n3\r\n4\r\n");
    int history = screen.scrollback_lines();
    CHECK(history > 0);
    parser.feed("\x1b[31m\x1b[2;3r\x1b[?7l\x1b[?6h\x1b[?25l\x1b[?2004h\x1b[?1h\x1b[3g\x1b[5 q");
    parser.feed("\x1b" "c");
    CHECK(screen.cursor_row() == 0 && screen.cursor_column() == 0);
    CHECK(screen.cell_at(0, 0).codepoint == U' ');
    CHECK(screen.scrollback_lines() == history);
    CHECK(screen.cursor_visible() && !screen.bracketed_paste() && !screen.application_cursor_keys());
    CHECK(screen.modes().autowrap && !screen.modes().origin && !screen.modes().cursor_blink);
    CHECK(screen.modes().cursor_shape == witty::CursorShape::Block);
    CHECK(screen.scroll_top() == 0);
    parser.feed("\t");
    CHECK(screen.cursor_column() == 8);
    parser.feed("\rA");
    CHECK(screen.cell_at(0, 0).style.foreground.is_default);
    return 0;
}

int test_full_reset_leaves_alternate_screen() {
    witty::Screen screen(10, 3);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("main\x1b[?1049hALT\x1b" "c");
    CHECK(!screen.alternate_screen_active());
    CHECK(screen.cell_at(0, 0).codepoint == U' ');
    return 0;
}

int test_keypad_mode_follows_esc_equals_and_greater() {
    witty::Screen screen(10, 3);
    witty::Parser parser(screen, [](const std::string&) {});
    CHECK(!screen.modes().application_keypad);
    parser.feed("\x1b=");
    CHECK(screen.modes().application_keypad);
    parser.feed("\x1b>");
    CHECK(!screen.modes().application_keypad);
    return 0;
}

int test_decscusr_sets_shape_and_blink() {
    witty::Screen screen(10, 3);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b[3 q");
    CHECK(screen.modes().cursor_shape == witty::CursorShape::Underline && screen.modes().cursor_blink);
    parser.feed("\x1b[4 q");
    CHECK(screen.modes().cursor_shape == witty::CursorShape::Underline && !screen.modes().cursor_blink);
    parser.feed("\x1b[6 q");
    CHECK(screen.modes().cursor_shape == witty::CursorShape::Bar && !screen.modes().cursor_blink);
    parser.feed("\x1b[5 q");
    CHECK(screen.modes().cursor_shape == witty::CursorShape::Bar && screen.modes().cursor_blink);
    parser.feed("\x1b[2 q");
    CHECK(screen.modes().cursor_shape == witty::CursorShape::Block && !screen.modes().cursor_blink);
    parser.feed("\x1b[1 q");
    CHECK(screen.modes().cursor_shape == witty::CursorShape::Block && screen.modes().cursor_blink);
    parser.feed("\x1b[ q");
    CHECK(screen.modes().cursor_shape == witty::CursorShape::Block && !screen.modes().cursor_blink);
    return 0;
}

int test_default_cursor_from_config_applies_at_start_reset_and_decscusr_0() {
    witty::Screen screen(10, 3);
    witty::Parser parser(screen, [](const std::string&) {});
    screen.set_default_cursor(witty::CursorShape::Bar, true);
    CHECK(screen.modes().cursor_shape == witty::CursorShape::Bar && screen.modes().cursor_blink);
    parser.feed("\x1b[4 q");
    CHECK(screen.modes().cursor_shape == witty::CursorShape::Underline && !screen.modes().cursor_blink);
    parser.feed("\x1b[0 q");
    CHECK(screen.modes().cursor_shape == witty::CursorShape::Bar && screen.modes().cursor_blink);
    parser.feed("\x1b[2 q\x1b" "c");
    CHECK(screen.modes().cursor_shape == witty::CursorShape::Bar && screen.modes().cursor_blink);
    return 0;
}

int test_decscusr_ignores_unknown_style() {
    witty::Screen screen(10, 3);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b[4 q\x1b[9 q");
    CHECK(screen.modes().cursor_shape == witty::CursorShape::Underline);
    return 0;
}

int test_esc_ind_and_nel() {
    witty::Screen screen(10, 3);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("ab\x1b" "D");
    CHECK(screen.cursor_row() == 1 && screen.cursor_column() == 2);
    parser.feed("\x1b" "E");
    CHECK(screen.cursor_row() == 2 && screen.cursor_column() == 0);
    return 0;
}

}  // namespace

int main() {
    int failures = test_full_reset_restores_everything_but_scrollback() +
                   test_full_reset_leaves_alternate_screen() +
                   test_keypad_mode_follows_esc_equals_and_greater() +
                   test_decscusr_sets_shape_and_blink() + test_decscusr_ignores_unknown_style() +
                   test_default_cursor_from_config_applies_at_start_reset_and_decscusr_0() +
                   test_esc_ind_and_nel();
    return failures == 0 ? 0 : 1;
}
