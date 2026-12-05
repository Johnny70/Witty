// MODULE: tests/settings_ui/theme_card_test
// RESPONSIBILITY: Test the color mixing the theme cards use for their quiet text.
// DEPENDS ON: settings_ui/theme_card.h
// EXPOSES: main
#include "check.h"
#include "settings_ui/theme_card.h"

namespace {

int test_blend_gives_the_ends_and_the_rounded_middle() {
    witty::Rgb black = {0, 0, 0};
    witty::Rgb white = {255, 255, 255};
    CHECK(witty::blend_colors(black, white, 0.0) == black);
    CHECK(witty::blend_colors(black, white, 1.0) == white);
    CHECK(witty::blend_colors(black, white, 0.5) == (witty::Rgb{128, 128, 128}));
    CHECK(witty::blend_colors(white, black, 0.25) == (witty::Rgb{191, 191, 191}));
    return 0;
}

}  // namespace

int main() { return test_blend_gives_the_ends_and_the_rounded_middle() == 0 ? 0 : 1; }
