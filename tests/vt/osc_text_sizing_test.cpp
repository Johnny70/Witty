// MODULE: tests/vt/osc_text_sizing_test
// RESPONSIBILITY: Test OSC 66 text sizing (text printed, cells reserved, bad input ignored).
// DEPENDS ON: vt/parser.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/parser.h"

namespace {

struct Terminal {
    witty::Screen screen{40, 4};
    std::string replies;
    witty::Parser parser{screen, [this](const std::string& text) { replies += text; }};
};

int test_plain_text_is_printed_without_padding() {
    Terminal terminal;
    terminal.parser.feed("\x1b]66;;abc\x07");
    CHECK(terminal.screen.cursor_column() == 3);
    CHECK(terminal.screen.cell_at(0, 0).codepoint == U'a');
    terminal.parser.feed("\x1b]66;s=1;d\x07");
    CHECK(terminal.screen.cursor_column() == 4);
    return 0;
}

int test_scale_reserves_scaled_width() {
    Terminal terminal;
    terminal.parser.feed("\x1b]66;s=2;ab\x07");
    CHECK(terminal.screen.cursor_column() == 4);
    terminal.parser.feed("\x1b]66;s=3:w=0;c\x07");
    CHECK(terminal.screen.cursor_column() == 7);
    return 0;
}

int test_explicit_width_wins_over_scale() {
    Terminal terminal;
    terminal.parser.feed("\x1b]66;w=5:s=2;ab\x07");
    CHECK(terminal.screen.cursor_column() == 5);
    terminal.parser.feed("\x1b]66;w=1;abc\x07");
    CHECK(terminal.screen.cursor_column() == 8);
    return 0;
}

int test_wide_characters_scale_by_their_cells() {
    Terminal terminal;
    terminal.parser.feed("\x1b]66;s=2;\xE6\x97\xA5\x07");
    CHECK(terminal.screen.cursor_column() == 4);
    return 0;
}

int test_invalid_input_is_ignored() {
    Terminal terminal;
    terminal.parser.feed("\x1b]66;abc\x07");
    terminal.parser.feed("\x1b]66;s=9;abc\x07");
    terminal.parser.feed("\x1b]66;s=0;abc\x07");
    terminal.parser.feed("\x1b]66;w=8;abc\x07");
    terminal.parser.feed("\x1b]66;sx;abc\x07");
    CHECK(terminal.screen.cursor_column() == 0);
    return 0;
}

int test_control_characters_are_removed_and_length_is_limited() {
    Terminal terminal;
    terminal.parser.feed(std::string("\x1b]66;;a\x01") + "b\x7f" + "c\x07");
    CHECK(terminal.screen.cursor_column() == 3);
    Terminal long_text;
    long_text.parser.feed("\x1b]66;;" + std::string(10000, 'x') + "\x07");
    CHECK(long_text.screen.cell_at(39, 0).codepoint == U'x');
    CHECK(long_text.screen.cursor_row() <= 3);
    return 0;
}

}  // namespace

int main() {
    int failures = test_plain_text_is_printed_without_padding() + test_scale_reserves_scaled_width() +
                   test_explicit_width_wins_over_scale() + test_wide_characters_scale_by_their_cells() +
                   test_invalid_input_is_ignored() + test_control_characters_are_removed_and_length_is_limited();
    return failures == 0 ? 0 : 1;
}
