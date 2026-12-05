// MODULE: tests/vt/sgr_test
// RESPONSIBILITY: Test SGR parameter handling.
// DEPENDS ON: vt/sgr.h
// EXPOSES: main
#include "check.h"
#include "vt/sgr.h"

namespace {

int test_empty_params_reset() {
    witty::Style style;
    style.bold = true;
    witty::apply_sgr(style, {});
    CHECK(style == witty::Style{});
    return 0;
}

int test_attributes_on_and_off() {
    witty::Style style;
    witty::apply_sgr(style, {1, 4, 7});
    CHECK(style.bold && style.underline == witty::UnderlineStyle::Single && style.inverse);
    witty::apply_sgr(style, {22, 24, 27});
    CHECK(!style.bold && style.underline == witty::UnderlineStyle::None && !style.inverse);
    return 0;
}

int test_sixteen_colors() {
    witty::Style style;
    witty::apply_sgr(style, {31, 102});
    CHECK(style.foreground.red == 197);
    CHECK(style.background.green == 198);
    witty::apply_sgr(style, {39, 49});
    CHECK(style.foreground.is_default && style.background.is_default);
    return 0;
}

int test_256_and_truecolor() {
    witty::Style style;
    witty::apply_sgr(style, {38, 5, 232, 48, 2, 1, 2, 3});
    CHECK(style.foreground.red == 8);
    CHECK(style.background.red == 1 && style.background.green == 2 && style.background.blue == 3);
    return 0;
}

int test_malformed_extended_color_stops_processing() {
    witty::Style style;
    witty::apply_sgr(style, {38, 2, 1, 2});
    CHECK(style.foreground.is_default);
    witty::apply_sgr(style, {38, 5, 300, 1});
    CHECK(style.foreground.is_default && !style.bold);
    return 0;
}

int test_omitted_parameter_means_reset() {
    witty::Style style;
    style.bold = true;
    witty::apply_sgr(style, {-1});
    CHECK(!style.bold);
    return 0;
}

int test_new_attributes_on_and_off() {
    witty::Style style;
    witty::apply_sgr(style, {2, 3, 5, 8, 9, 21});
    CHECK(style.dim && style.italic && style.blink && style.hidden && style.strikethrough);
    CHECK(style.underline == witty::UnderlineStyle::Double);
    witty::apply_sgr(style, {23, 25, 28, 29, 24});
    CHECK(!style.italic && !style.blink && !style.hidden && !style.strikethrough);
    CHECK(style.underline == witty::UnderlineStyle::None && style.dim);
    witty::apply_sgr(style, {22});
    CHECK(!style.dim);
    witty::apply_sgr(style, {6});
    CHECK(style.blink);
    return 0;
}

int test_22_clears_bold_and_dim() {
    witty::Style style;
    witty::apply_sgr(style, {1, 2, 22});
    CHECK(!style.bold && !style.dim);
    return 0;
}

int test_underline_styles_with_colons() {
    witty::Style style;
    const witty::UnderlineStyle expected[] = {
        witty::UnderlineStyle::None,   witty::UnderlineStyle::Single, witty::UnderlineStyle::Double,
        witty::UnderlineStyle::Curly,  witty::UnderlineStyle::Dotted, witty::UnderlineStyle::Dashed};
    for (int code = 0; code <= 5; ++code) {
        witty::apply_sgr(style, {4, code}, {false, true});
        CHECK(style.underline == expected[code]);
    }
    witty::apply_sgr(style, {4, 3, 1}, {false, true, false});
    CHECK(style.underline == witty::UnderlineStyle::Curly && style.bold);
    return 0;
}

int test_colon_group_does_not_leak_into_attributes() {
    witty::Style style;
    witty::apply_sgr(style, {4, 3}, {false, true});
    CHECK(!style.italic);
    witty::apply_sgr(style, {9, 3}, {false, true});
    CHECK(!style.italic && !style.strikethrough);
    return 0;
}

int test_underline_color() {
    witty::Style style;
    witty::apply_sgr(style, {58, 2, 10, 20, 30});
    CHECK(!style.underline_color.is_default && style.underline_color.red == 10 &&
          style.underline_color.blue == 30);
    witty::apply_sgr(style, {59});
    CHECK(style.underline_color.is_default);
    witty::apply_sgr(style, {58, 5, 232}, {false, true, true});
    CHECK(style.underline_color.red == 8);
    return 0;
}

int test_colon_truecolor_with_and_without_color_space() {
    witty::Style style;
    witty::apply_sgr(style, {38, 2, 1, 2, 3}, {false, true, true, true, true});
    CHECK(style.foreground.red == 1 && style.foreground.green == 2 && style.foreground.blue == 3);
    witty::apply_sgr(style, {48, 2, -1, 4, 5, 6}, {false, true, true, true, true, true});
    CHECK(style.background.red == 4 && style.background.green == 5 && style.background.blue == 6);
    witty::apply_sgr(style, {38, 5, 232}, {false, true, true});
    CHECK(style.foreground.red == 8);
    return 0;
}

int test_malformed_colon_color_is_ignored_and_processing_continues() {
    witty::Style style;
    witty::apply_sgr(style, {38, 2, 1, 2, 1}, {false, true, true, true, false});
    CHECK(style.foreground.is_default && style.bold);
    witty::apply_sgr(style, {38, 5, 300}, {false, true, true});
    CHECK(style.foreground.is_default);
    witty::apply_sgr(style, {99, 4}, {false, true});
    CHECK(style.underline == witty::UnderlineStyle::None);
    return 0;
}

}  // namespace

int main() {
    int failures = test_empty_params_reset() + test_attributes_on_and_off() +
                   test_sixteen_colors() + test_256_and_truecolor() +
                   test_malformed_extended_color_stops_processing() +
                   test_omitted_parameter_means_reset() + test_new_attributes_on_and_off() +
                   test_22_clears_bold_and_dim() + test_underline_styles_with_colons() +
                   test_colon_group_does_not_leak_into_attributes() + test_underline_color() +
                   test_colon_truecolor_with_and_without_color_space() +
                   test_malformed_colon_color_is_ignored_and_processing_continues();
    return failures == 0 ? 0 : 1;
}
