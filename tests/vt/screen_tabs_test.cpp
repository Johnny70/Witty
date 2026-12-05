// MODULE: tests/vt/screen_tabs_test
// RESPONSIBILITY: Test tab stops (HTS, TBC, CHT, CBT, TAB) and REP through the parser.
// DEPENDS ON: vt/parser.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/parser.h"

namespace {

int test_tab_uses_default_stops_and_stops_at_last_column() {
    witty::Screen screen(20, 2);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\t");
    CHECK(screen.cursor_column() == 8);
    parser.feed("\t\t");
    CHECK(screen.cursor_column() == 19);
    return 0;
}

int test_hts_sets_a_stop_at_the_cursor() {
    witty::Screen screen(20, 2);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b[4G\x1bH\r\t");
    CHECK(screen.cursor_column() == 3);
    parser.feed("\t");
    CHECK(screen.cursor_column() == 8);
    return 0;
}

int test_tbc_clears_current_and_all_stops() {
    witty::Screen screen(20, 2);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b[9G\x1b[g\r\t");
    CHECK(screen.cursor_column() == 16);
    parser.feed("\x1b[3g\r\t");
    CHECK(screen.cursor_column() == 19);
    return 0;
}

int test_cht_and_cbt_move_several_stops() {
    witty::Screen screen(30, 2);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b[2I");
    CHECK(screen.cursor_column() == 16);
    parser.feed("\x1b[Z");
    CHECK(screen.cursor_column() == 8);
    parser.feed("\x1b[5Z");
    CHECK(screen.cursor_column() == 0);
    return 0;
}

int test_tab_clears_pending_wrap() {
    witty::Screen screen(4, 2);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("abcd\tX");
    CHECK(screen.cell_at(3, 0).codepoint == U'X');
    CHECK(screen.cursor_row() == 0);
    return 0;
}

int test_resize_adds_default_stops_for_new_columns() {
    witty::Screen screen(10, 2);
    witty::Parser parser(screen, [](const std::string&) {});
    screen.resize(30, 2);
    parser.feed("\x1b[17G\r\t\t");
    CHECK(screen.cursor_column() == 16);
    return 0;
}

int test_rep_repeats_last_character() {
    witty::Screen screen(10, 2);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b[3b");
    CHECK(screen.cursor_column() == 0);
    parser.feed("a\x1b[3b");
    CHECK(screen.cursor_column() == 4);
    CHECK(screen.cell_at(3, 0).codepoint == U'a');
    parser.feed("\x1b[b");
    CHECK(screen.cursor_column() == 5);
    return 0;
}

int test_rep_wraps_like_normal_text() {
    witty::Screen screen(3, 2);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("x\x1b[4b");
    CHECK(screen.cell_at(2, 0).codepoint == U'x');
    CHECK(screen.cell_at(0, 1).codepoint == U'x' && screen.cell_at(1, 1).codepoint == U'x');
    return 0;
}

}  // namespace

int main() {
    int failures = test_tab_uses_default_stops_and_stops_at_last_column() +
                   test_hts_sets_a_stop_at_the_cursor() + test_tbc_clears_current_and_all_stops() +
                   test_cht_and_cbt_move_several_stops() + test_tab_clears_pending_wrap() +
                   test_resize_adds_default_stops_for_new_columns() +
                   test_rep_repeats_last_character() + test_rep_wraps_like_normal_text();
    return failures == 0 ? 0 : 1;
}
