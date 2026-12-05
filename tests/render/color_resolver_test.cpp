// MODULE: tests/render/color_resolver_test
// RESPONSIBILITY: Test resolving cell styles to drawing colors.
// DEPENDS ON: render/color_resolver.h
// EXPOSES: main
#include "check.h"
#include "render/color_resolver.h"

namespace {

witty::Color rgb(int red, int green, int blue) {
    witty::Color color;
    color.is_default = false;
    color.red = static_cast<unsigned char>(red);
    color.green = static_cast<unsigned char>(green);
    color.blue = static_cast<unsigned char>(blue);
    return color;
}

int test_default_style_uses_window_background() {
    witty::CellColors colors = witty::resolve_cell_colors(witty::Style{}, false, witty::default_theme());
    CHECK(colors.background_is_default);
    CHECK(witty::same_color(colors.background, witty::color_from_rgb(witty::default_theme().background)));
    CHECK(colors.foreground.r > colors.background.r);
    return 0;
}

int test_explicit_background_is_not_default() {
    witty::Style style;
    style.background = rgb(255, 0, 0);
    witty::CellColors colors = witty::resolve_cell_colors(style, false, witty::default_theme());
    CHECK(!colors.background_is_default);
    CHECK(colors.background.r == 1.0f && colors.background.g == 0.0f);
    return 0;
}

int test_invert_swaps_colors() {
    witty::Style style;
    style.foreground = rgb(255, 0, 0);
    witty::CellColors normal = witty::resolve_cell_colors(style, false, witty::default_theme());
    witty::CellColors inverted = witty::resolve_cell_colors(style, true, witty::default_theme());
    CHECK(witty::same_color(normal.foreground, inverted.background));
    CHECK(witty::same_color(normal.background, inverted.foreground));
    CHECK(!inverted.background_is_default);
    return 0;
}

int test_dim_mixes_foreground_into_background() {
    witty::Style style;
    style.foreground = rgb(200, 200, 200);
    style.background = rgb(0, 0, 0);
    style.dim = true;
    witty::CellColors dimmed = witty::resolve_cell_colors(style, false, witty::default_theme());
    witty::Style plain_style;
    plain_style.foreground = style.foreground;
    plain_style.background = style.background;
    witty::CellColors normal = witty::resolve_cell_colors(plain_style, false, witty::default_theme());
    CHECK(dimmed.foreground.r < normal.foreground.r && dimmed.foreground.r > 0.0f);
    CHECK(witty::same_color(dimmed.background, normal.background));
    return 0;
}

int test_underline_color_defaults_to_foreground() {
    witty::Style style;
    style.foreground = rgb(255, 0, 0);
    witty::CellColors colors = witty::resolve_cell_colors(style, false, witty::default_theme());
    CHECK(witty::same_color(colors.underline, colors.foreground));
    style.underline_color = rgb(0, 0, 255);
    colors = witty::resolve_cell_colors(style, false, witty::default_theme());
    CHECK(colors.underline.b == 1.0f && colors.underline.r == 0.0f);
    return 0;
}

}  // namespace

int main() {
    int failures = test_dim_mixes_foreground_into_background() +
                   test_underline_color_defaults_to_foreground() +
                   test_default_style_uses_window_background() +
                   test_explicit_background_is_not_default() + test_invert_swaps_colors();
    return failures == 0 ? 0 : 1;
}
