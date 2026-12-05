// MODULE: tests/welcome/terminal_text_test
// RESPONSIBILITY: Test the gradient, the color code and the width of text with escape sequences.
// DEPENDS ON: welcome/terminal_text.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "welcome/terminal_text.h"

namespace {

int test_gradient_starts_cyan_and_ends_orange() {
    witty::Rgb start = witty::gradient_color(0.0);
    witty::Rgb end = witty::gradient_color(1.0);
    CHECK(start.red == 0 && start.green == 220 && start.blue == 255);
    CHECK(end.red == 255 && end.green == 150 && end.blue == 70);
    witty::Rgb middle = witty::gradient_color(0.5);
    CHECK(middle.red == 160 && middle.green == 100 && middle.blue == 255);
    return 0;
}

int test_gradient_clamps_outside_the_range() {
    CHECK(witty::gradient_color(-3.0).green == witty::gradient_color(0.0).green);
    CHECK(witty::gradient_color(7.0).red == witty::gradient_color(1.0).red);
    return 0;
}

int test_color_code_is_truecolor_and_clamped() {
    CHECK(witty::foreground_code({1, 2, 3}) == "\x1b[38;2;1;2;3m");
    CHECK(witty::foreground_code({-5, 300, 255}) == "\x1b[38;2;0;255;255m");
    return 0;
}

int test_visible_columns_skip_escapes_and_count_utf8_characters() {
    CHECK(witty::visible_columns("abc") == 3);
    CHECK(witty::visible_columns("\x1b[38;2;1;2;3mab\x1b[0m") == 2);
    CHECK(witty::visible_columns("\xE2\x9C\x93 ok") == 4);  // check mark + space + 2 letters
    CHECK(witty::visible_columns("") == 0);
    return 0;
}

int test_pad_to_columns_only_pads() {
    CHECK(witty::pad_to_columns("ab", 5) == "ab   ");
    CHECK(witty::pad_to_columns("abcdef", 3) == "abcdef");
    CHECK(witty::visible_columns(witty::pad_to_columns("\x1b[1mab\x1b[0m", 6)) == 6);
    return 0;
}

}  // namespace

int main() {
    int failures = test_gradient_starts_cyan_and_ends_orange() + test_gradient_clamps_outside_the_range() +
                   test_color_code_is_truecolor_and_clamped() + test_visible_columns_skip_escapes_and_count_utf8_characters() +
                   test_pad_to_columns_only_pads();
    return failures == 0 ? 0 : 1;
}
