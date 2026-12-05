// MODULE: tests/theme/hex_color_test
// RESPONSIBILITY: Test parsing of #rrggbb colors and the default theme.
// DEPENDS ON: theme/hex_color.h, theme/theme.h
// EXPOSES: main
#include "check.h"
#include "theme/hex_color.h"
#include "theme/theme.h"

namespace {

int test_valid_colors_parse() {
    witty::Rgb color = {0, 0, 0};
    CHECK(witty::parse_hex_color("#1a2B3c", color));
    CHECK(color == (witty::Rgb{0x1a, 0x2b, 0x3c}));
    CHECK(witty::parse_hex_color("#000000", color));
    CHECK(color == (witty::Rgb{0, 0, 0}));
    return 0;
}

int test_color_is_written_back() {
    CHECK(witty::format_hex_color(witty::Rgb{0x1a, 0x2b, 0x3c}) == "#1a2b3c");
    CHECK(witty::format_hex_color(witty::Rgb{0, 0, 0}) == "#000000");
    witty::Rgb round_trip = {0, 0, 0};
    CHECK(witty::parse_hex_color(witty::format_hex_color(witty::Rgb{255, 128, 1}), round_trip));
    CHECK(round_trip == (witty::Rgb{255, 128, 1}));
    return 0;
}

int test_invalid_colors_are_rejected_and_leave_the_value() {
    witty::Rgb color = {1, 2, 3};
    CHECK(!witty::parse_hex_color("", color));
    CHECK(!witty::parse_hex_color("123456", color));
    CHECK(!witty::parse_hex_color("#12345", color));
    CHECK(!witty::parse_hex_color("#1234567", color));
    CHECK(!witty::parse_hex_color("#12345g", color));
    CHECK(!witty::parse_hex_color("# 12345", color));
    CHECK(color == (witty::Rgb{1, 2, 3}));
    return 0;
}

int test_default_theme_is_campbell() {
    witty::Theme theme = witty::default_theme();
    CHECK(theme.background == (witty::Rgb{12, 12, 12}));
    CHECK(theme.foreground == (witty::Rgb{204, 204, 204}));
    CHECK(theme.ansi[1] == (witty::Rgb{197, 15, 31}));
    return 0;
}

}  // namespace

int main() {
    int failures = test_valid_colors_parse() + test_invalid_colors_are_rejected_and_leave_the_value() +
                   test_default_theme_is_campbell() + test_color_is_written_back();
    return failures == 0 ? 0 : 1;
}
