// MODULE: tests/theme/builtin_themes_test
// RESPONSIBILITY: Test the built-in themes and the theme key of witty.conf.
// DEPENDS ON: theme/builtin_themes.h, config/config_parser.h
// EXPOSES: main
#include <cmath>
#include <cstdio>
#include <set>

#include "check.h"
#include "config/config_parser.h"
#include "theme/builtin_themes.h"

namespace {

double channel_luminance(int value) {
    double normal = value / 255.0;
    return normal <= 0.03928 ? normal / 12.92 : std::pow((normal + 0.055) / 1.055, 2.4);
}

double luminance(const witty::Rgb& color) {
    return 0.2126 * channel_luminance(color.red) + 0.7152 * channel_luminance(color.green) +
           0.0722 * channel_luminance(color.blue);
}

// WCAG contrast ratio between two colors, 1 (equal) to 21 (black on white).
double contrast(const witty::Rgb& first, const witty::Rgb& second) {
    double lighter = std::fmax(luminance(first), luminance(second));
    double darker = std::fmin(luminance(first), luminance(second));
    return (lighter + 0.05) / (darker + 0.05);
}

bool is_classic(const std::string& name) {
    return name == "campbell" || name == "dracula" || name == "solarized-dark" || name == "gruvbox-dark";
}

int test_every_listed_name_exists_and_unknown_names_do_not() {
    for (const std::string& name : witty::builtin_theme_names()) {
        CHECK(witty::builtin_theme(name).has_value());
    }
    CHECK(!witty::builtin_theme("nope").has_value());
    CHECK(!witty::builtin_theme("").has_value());
    return 0;
}

int test_campbell_is_the_default_theme() {
    CHECK(witty::builtin_theme("campbell").value().ansi == witty::default_theme().ansi);
    return 0;
}

int test_themes_differ_and_have_the_expected_background() {
    CHECK(witty::builtin_theme("dracula").value().background == (witty::Rgb{40, 42, 54}));
    CHECK(witty::builtin_theme("solarized-dark").value().background == (witty::Rgb{0, 43, 54}));
    CHECK(witty::builtin_theme("gruvbox-dark").value().ansi[1] == (witty::Rgb{204, 36, 29}));
    return 0;
}

int test_theme_line_sets_all_colors_and_later_lines_adjust_it() {
    witty::ParsedConfig parsed = witty::parse_config("theme dracula\ncolor1 #010203\ncursor_color #ffffff\n");
    CHECK(parsed.issues.empty());
    CHECK(parsed.config.theme.background == (witty::Rgb{40, 42, 54}));
    CHECK(parsed.config.theme.ansi[1] == (witty::Rgb{1, 2, 3}));
    CHECK(parsed.config.theme.ansi[2] == (witty::Rgb{80, 250, 123}));
    return 0;
}

int test_unknown_theme_name_is_reported() {
    witty::ParsedConfig parsed = witty::parse_config("theme neon\n");
    CHECK(parsed.issues.size() == 1 && parsed.issues[0].message.find("dracula") != std::string::npos);
    CHECK(parsed.config.theme.background == witty::default_theme().background);
    return 0;
}

int test_names_are_unique_and_the_classic_four_come_first() {
    std::vector<std::string> names = witty::builtin_theme_names();
    CHECK(std::set<std::string>(names.begin(), names.end()).size() == names.size());
    CHECK(names.size() >= 13);
    CHECK(names[0] == "campbell" && names[3] == "gruvbox-dark");
    return 0;
}

int test_showcase_themes_set_cursor_and_selection() {
    for (const std::string& name : witty::builtin_theme_names()) {
        witty::Theme theme = witty::builtin_theme(name).value();
        bool all_set = theme.cursor.has_value() && theme.selection_background.has_value() &&
                       theme.selection_foreground.has_value();
        if (is_classic(name) == all_set) {
            std::fprintf(stderr, "theme %s: classic themes leave them unset, all others set all three\n", name.c_str());
            return 1;
        }
    }
    return 0;
}

int test_showcase_themes_are_readable() {
    for (const std::string& name : witty::builtin_theme_names()) {
        if (is_classic(name)) {
            continue;
        }
        witty::Theme theme = witty::builtin_theme(name).value();
        bool ok = contrast(theme.foreground, theme.background) >= 6.5 &&
                  contrast(*theme.selection_foreground, *theme.selection_background) >= 4.5 &&
                  contrast(*theme.cursor, theme.background) >= 4.5 &&
                  contrast(theme.foreground, *theme.selection_background) >= 4.5;
        for (int index : {1, 2, 3, 4, 5, 6, 9, 10, 11, 12, 13, 14}) {
            ok = ok && contrast(theme.ansi[index], theme.background) >= 3.0;
        }
        if (!ok) {
            std::fprintf(stderr, "theme %s is not readable enough\n", name.c_str());
            return 1;
        }
    }
    return 0;
}

}  // namespace

int main() {
    int failures = test_every_listed_name_exists_and_unknown_names_do_not() + test_campbell_is_the_default_theme() +
                   test_themes_differ_and_have_the_expected_background() +
                   test_theme_line_sets_all_colors_and_later_lines_adjust_it() + test_unknown_theme_name_is_reported() +
                   test_names_are_unique_and_the_classic_four_come_first() +
                   test_showcase_themes_set_cursor_and_selection() + test_showcase_themes_are_readable();
    return failures == 0 ? 0 : 1;
}
