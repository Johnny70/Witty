// MODULE: tests/vt/palette_test
// RESPONSIBILITY: Test the 256-color palette mapping.
// DEPENDS ON: vt/palette.h
// EXPOSES: main
#include "check.h"
#include "vt/palette.h"

namespace {

int test_base_colors() {
    witty::Color red = witty::palette_color(1);
    CHECK(!red.is_default);
    CHECK(red.red == 197 && red.green == 15 && red.blue == 31);
    return 0;
}

int test_cube_and_gray() {
    witty::Color cube_start = witty::palette_color(16);
    CHECK(cube_start.red == 0 && cube_start.green == 0 && cube_start.blue == 0);
    witty::Color cube_end = witty::palette_color(231);
    CHECK(cube_end.red == 255 && cube_end.green == 255 && cube_end.blue == 255);
    witty::Color gray = witty::palette_color(232);
    CHECK(gray.red == 8 && gray.green == 8 && gray.blue == 8);
    CHECK(witty::palette_color(255).red == 238);
    return 0;
}

int test_out_of_range_is_default() {
    CHECK(witty::palette_color(-1).is_default);
    CHECK(witty::palette_color(256).is_default);
    return 0;
}

}  // namespace

int main() {
    int failures = test_base_colors() + test_cube_and_gray() + test_out_of_range_is_default();
    return failures == 0 ? 0 : 1;
}
