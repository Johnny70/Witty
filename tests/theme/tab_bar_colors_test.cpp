// MODULE: tests/theme/tab_bar_colors_test
// RESPONSIBILITY: Test that the tab bar colors are readable for every built-in theme.
// DEPENDS ON: theme/tab_bar_colors.h, theme/builtin_themes.h
// EXPOSES: main
#include <cmath>
#include <cstdio>

#include "check.h"
#include "theme/builtin_themes.h"
#include "theme/tab_bar_colors.h"

namespace {

double channel_luminance(int value) {
    double normal = value / 255.0;
    return normal <= 0.03928 ? normal / 12.92 : std::pow((normal + 0.055) / 1.055, 2.4);
}

double luminance(const witty::Rgb& color) {
    return 0.2126 * channel_luminance(color.red) + 0.7152 * channel_luminance(color.green) +
           0.0722 * channel_luminance(color.blue);
}

double contrast(const witty::Rgb& first, const witty::Rgb& second) {
    double lighter = std::fmax(luminance(first), luminance(second));
    double darker = std::fmin(luminance(first), luminance(second));
    return (lighter + 0.05) / (darker + 0.05);
}

int test_the_active_tab_is_the_terminal_background_with_the_text_color() {
    witty::Theme theme = witty::default_theme();
    witty::TabBarColors colors = witty::tab_bar_colors(theme);
    CHECK(colors.active_tab == theme.background);
    CHECK(colors.active_text == theme.foreground);
    CHECK(witty::tab_bar_colors(theme).bar == colors.bar);
    return 0;
}

int test_every_theme_gives_readable_labels_and_a_visible_bar() {
    for (const std::string& name : witty::builtin_theme_names()) {
        witty::Theme theme = witty::builtin_theme(name).value();
        witty::TabBarColors colors = witty::tab_bar_colors(theme);
        bool ok = contrast(colors.active_text, colors.active_tab) >= 4.5 &&
                  contrast(colors.inactive_text, colors.inactive_tab) >= 3.0 &&
                  colors.bar != colors.active_tab && colors.inactive_tab != colors.bar;
        if (!ok) {
            std::fprintf(stderr, "theme %s: the tab bar is not readable\n", name.c_str());
            return 1;
        }
    }
    return 0;
}

}  // namespace

int main() {
    int failures = test_the_active_tab_is_the_terminal_background_with_the_text_color() +
                   test_every_theme_gives_readable_labels_and_a_visible_bar();
    return failures == 0 ? 0 : 1;
}
