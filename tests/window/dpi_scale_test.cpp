// MODULE: tests/window/dpi_scale_test
// RESPONSIBILITY: Test dpi scaling of sizes.
// DEPENDS ON: window/dpi_scale.h
// EXPOSES: main
#include "check.h"
#include "window/dpi_scale.h"

namespace {

int test_base_dpi_changes_nothing() {
    CHECK(witty::scale_for_dpi(900, 96) == 900);
    CHECK(witty::scale_font_size_for_dpi(18.0f, 96) == 18.0f);
    return 0;
}

int test_higher_dpi_scales_up_and_rounds() {
    CHECK(witty::scale_for_dpi(900, 144) == 1350);  // 150%
    CHECK(witty::scale_for_dpi(5, 120) == 6);       // 6.25 rounds down, 125%
    CHECK(witty::scale_for_dpi(7, 120) == 9);       // 8.75 rounds up
    CHECK(witty::scale_font_size_for_dpi(18.0f, 192) == 36.0f);
    return 0;
}

int test_invalid_dpi_is_treated_as_base() {
    CHECK(witty::scale_for_dpi(100, 0) == 100);
    CHECK(witty::scale_for_dpi(100, -5) == 100);
    CHECK(witty::scale_font_size_for_dpi(18.0f, 0) == 18.0f);
    return 0;
}

}  // namespace

int main() {
    int failures = test_base_dpi_changes_nothing() + test_higher_dpi_scales_up_and_rounds() +
                   test_invalid_dpi_is_treated_as_base();
    return failures == 0 ? 0 : 1;
}
