// MODULE: tests/vt/parser_test
// RESPONSIBILITY: Test the VT state machine end to end against a Screen.
// DEPENDS ON: vt/parser.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/parser.h"

namespace {

int test_text_and_newline() {
    witty::Screen screen(10, 3);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("hi\r\nyo");
    CHECK(screen.cell_at(0, 0).codepoint == U'h' && screen.cell_at(1, 0).codepoint == U'i');
    CHECK(screen.cell_at(0, 1).codepoint == U'y');
    return 0;
}

int test_utf8_text() {
    witty::Screen screen(10, 1);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\xC3\xA5\xE2\x82\xAC");
    CHECK(screen.cell_at(0, 0).codepoint == 0xE5 && screen.cell_at(1, 0).codepoint == 0x20AC);
    return 0;
}

int test_csi_cursor_and_color() {
    witty::Screen screen(10, 3);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b[2;3H\x1b[31mX\x1b[0mY");
    CHECK(screen.cell_at(2, 1).codepoint == U'X');
    CHECK(screen.cell_at(2, 1).style.foreground.red == 197);
    CHECK(screen.cell_at(3, 1).codepoint == U'Y' && screen.cell_at(3, 1).style == witty::Style{});
    return 0;
}

int test_sequence_split_across_feeds() {
    witty::Screen screen(10, 3);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b[");
    parser.feed("2;");
    parser.feed("3HZ");
    CHECK(screen.cell_at(2, 1).codepoint == U'Z');
    return 0;
}

int test_osc_title_is_swallowed() {
    witty::Screen screen(10, 1);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b]0;my title\x07" "a\x1b]2;x\x1b\\" "b");
    CHECK(screen.cell_at(0, 0).codepoint == U'a' && screen.cell_at(1, 0).codepoint == U'b');
    return 0;
}

int test_device_status_report_reply() {
    witty::Screen screen(10, 3);
    std::string replies;
    witty::Parser parser(screen, [&](const std::string& text) { replies += text; });
    parser.feed("ab\x1b[6n");
    CHECK(replies == "\x1b[1;3R");
    return 0;
}

int test_escape_sequences_save_restore_and_reverse_index() {
    witty::Screen screen(10, 3);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b[2;2H\x1b" "7\x1b[1;1H\x1b" "8");
    CHECK(screen.cursor_row() == 1 && screen.cursor_column() == 1);
    parser.feed("\x1b[1;1H\x1bM");
    CHECK(screen.cursor_row() == 0);
    return 0;
}

int test_charset_designation_consumes_one_byte() {
    witty::Screen screen(10, 1);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b(Bq");
    CHECK(screen.cell_at(0, 0).codepoint == U'q');
    return 0;
}

int test_escape_inside_csi_restarts_sequence() {
    witty::Screen screen(10, 3);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b[12\x1b[2;2Hq");
    CHECK(screen.cell_at(1, 1).codepoint == U'q');
    return 0;
}

int test_sgr_colon_underline_style_is_not_an_attribute() {
    witty::Screen screen(10, 3);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b[4:3mA");
    CHECK(screen.cell_at(0, 0).style.underline == witty::UnderlineStyle::Curly);
    CHECK(!screen.cell_at(0, 0).style.italic);
    parser.feed("\x1b[0;4:5;3mB");
    CHECK(screen.cell_at(1, 0).style.underline == witty::UnderlineStyle::Dashed);
    CHECK(screen.cell_at(1, 0).style.italic);
    return 0;
}

int test_sgr_colon_colors_from_bytes() {
    witty::Screen screen(10, 3);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b[38:2::10:20:30;48:5:232mA\x1b[58:2:1:2:3;53mB");
    const witty::Style& first = screen.cell_at(0, 0).style;
    CHECK(first.foreground.red == 10 && first.foreground.green == 20 && first.foreground.blue == 30);
    CHECK(first.background.red == 8);
    const witty::Style& second = screen.cell_at(1, 0).style;
    CHECK(second.underline_color.red == 1 && second.underline_color.blue == 3);
    return 0;
}

int test_colon_in_other_sequences_still_separates_parameters() {
    witty::Screen screen(10, 5);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("\x1b[3:4H");
    CHECK(screen.cursor_row() == 2 && screen.cursor_column() == 3);
    return 0;
}

}  // namespace

int main() {
    int failures = test_text_and_newline() + test_utf8_text() + test_csi_cursor_and_color() +
                   test_sequence_split_across_feeds() + test_osc_title_is_swallowed() +
                   test_device_status_report_reply() +
                   test_escape_sequences_save_restore_and_reverse_index() +
                   test_charset_designation_consumes_one_byte() +
                   test_escape_inside_csi_restarts_sequence() +
                   test_sgr_colon_underline_style_is_not_an_attribute() +
                   test_sgr_colon_colors_from_bytes() +
                   test_colon_in_other_sequences_still_separates_parameters();
    return failures == 0 ? 0 : 1;
}
