// MODULE: tests/config/theme_settings_test
// RESPONSIBILITY: Test the color keys of witty.conf and their effect on the terminal.
// DEPENDS ON: config/theme_settings.h, config/config_parser.h, vt/screen.h, vt/parser.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "config/config_parser.h"
#include "config/theme_settings.h"
#include "vt/parser.h"
#include "vt/screen.h"

namespace {

int test_cursor_and_selection_colors_are_optional_theme_keys() {
    witty::Theme theme = witty::default_theme();
    CHECK(!theme.cursor.has_value() && !theme.selection_background.has_value());
    CHECK(witty::apply_theme_setting("cursor_color", "#ff8800", theme).empty());
    CHECK(witty::apply_theme_setting("selection_background", "#112233", theme).empty());
    CHECK(theme.cursor.value() == (witty::Rgb{255, 136, 0}));
    CHECK(theme.selection_background.value() == (witty::Rgb{0x11, 0x22, 0x33}));
    CHECK(!theme.selection_foreground.has_value());
    CHECK(!witty::apply_theme_setting("cursor_color", "orange", theme).empty());
    return 0;
}

int test_colors_are_read_back_as_text() {
    witty::Theme theme = witty::default_theme();
    CHECK(witty::read_theme_setting("background", theme) == "#0c0c0c");
    CHECK(witty::read_theme_setting("color1", theme) == "#c50f1f");
    CHECK(witty::read_theme_setting("cursor_color", theme).empty());
    CHECK(witty::apply_theme_setting("cursor_color", "#ff8800", theme).empty());
    CHECK(witty::read_theme_setting("cursor_color", theme) == "#ff8800");
    return 0;
}

int test_applying_a_color_and_rejecting_a_bad_one() {
    witty::Theme theme = witty::default_theme();
    CHECK(witty::apply_theme_setting("color2", "#00ff00", theme).empty());
    CHECK(theme.ansi[2] == (witty::Rgb{0, 255, 0}));
    CHECK(!witty::apply_theme_setting("background", "green", theme).empty());
    CHECK(theme.background == witty::default_theme().background);
    return 0;
}

int test_config_file_sets_colors_and_reports_bad_ones() {
    witty::ParsedConfig parsed =
        witty::parse_config("background #101820\ncolor1 #ff0000\ncolor1 nope\nforeground #12\n");
    CHECK(parsed.config.theme.background == (witty::Rgb{0x10, 0x18, 0x20}));
    CHECK(parsed.config.theme.ansi[1] == (witty::Rgb{255, 0, 0}));
    CHECK(parsed.issues.size() == 2);
    CHECK(parsed.config.theme.foreground == witty::default_theme().foreground);
    return 0;
}

int test_look_keys_set_effect_strength_and_border() {
    witty::ParsedConfig parsed = witty::parse_config(
        "theme star-wars\nscreen_effect crt\neffect_strength 150\nborder_percent 6\nborder_color #204060\n");
    CHECK(parsed.issues.empty());
    CHECK(parsed.config.theme.effect == witty::ScreenEffect::Crt);
    CHECK(parsed.config.theme.effect_strength == 150);
    CHECK(parsed.config.theme.border == (witty::Rgb{0x20, 0x40, 0x60}));
    CHECK(parsed.config.theme.border_share > 0.059f && parsed.config.theme.border_share < 0.061f);
    CHECK(witty::read_theme_setting("screen_effect", parsed.config.theme) == "crt");
    CHECK(witty::read_theme_setting("border_percent", parsed.config.theme) == "6");
    CHECK(witty::read_theme_setting("border_color", parsed.config.theme) == "#204060");
    return 0;
}

int test_bad_look_values_are_rejected_and_change_nothing() {
    witty::Theme theme = witty::default_theme();
    CHECK(!witty::apply_theme_setting("screen_effect", "disco", theme).empty());
    CHECK(!witty::apply_theme_setting("effect_strength", "5", theme).empty());
    CHECK(!witty::apply_theme_setting("effect_strength", "201", theme).empty());
    CHECK(!witty::apply_theme_setting("border_percent", "16", theme).empty());
    CHECK(!witty::apply_theme_setting("border_percent", "x", theme).empty());
    CHECK(theme.effect == witty::ScreenEffect::None && theme.effect_strength == 100 && theme.border_share == 0.0f);
    CHECK(witty::read_theme_setting("border_color", theme).empty());  // no border, so no color to show
    return 0;
}

int test_screen_uses_its_theme_for_sgr_and_color_queries() {
    witty::Screen screen(10, 2);
    std::string reply;
    witty::Parser parser(screen, [&reply](const std::string& text) { reply += text; });
    witty::Theme theme = witty::default_theme();
    theme.ansi[1] = {1, 2, 3};
    theme.background = {0x10, 0x20, 0x30};
    screen.set_theme(theme);
    parser.feed("\x1b[31mx\x1b[38;5;1my\x1b[97mz\x1b]11;?\x07");
    CHECK(screen.cell_at(0, 0).style.foreground.red == 1 && screen.cell_at(0, 0).style.foreground.blue == 3);
    CHECK(screen.cell_at(1, 0).style.foreground.green == 2);
    CHECK(screen.cell_at(2, 0).style.foreground.red == 242);  // color15 is unchanged
    CHECK(reply == "\x1b]11;rgb:1010/2020/3030\x1b\\");
    return 0;
}

}  // namespace

int main() {
    int failures = test_cursor_and_selection_colors_are_optional_theme_keys() + test_colors_are_read_back_as_text() +
                   test_applying_a_color_and_rejecting_a_bad_one() +
                   test_config_file_sets_colors_and_reports_bad_ones() +
                   test_look_keys_set_effect_strength_and_border() + test_bad_look_values_are_rejected_and_change_nothing() +
                   test_screen_uses_its_theme_for_sgr_and_color_queries();
    return failures == 0 ? 0 : 1;
}
