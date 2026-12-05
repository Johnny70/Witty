// MODULE: tests/config/setting_schema_test
// RESPONSIBILITY: Test the setting table, value validation and that the parser agrees with the table.
// DEPENDS ON: config/setting_schema.h, config/setting_validation.h, config/config_parser.h
// EXPOSES: main
#include <set>

#include "check.h"
#include "config/config_parser.h"
#include "config/setting_schema.h"
#include "config/setting_validation.h"

namespace {

int test_keys_are_unique_and_found() {
    std::vector<witty::SettingSpec> settings = witty::all_settings();
    std::set<std::string> keys;
    for (const witty::SettingSpec& spec : settings) {
        CHECK(keys.insert(spec.key).second);
        CHECK(!spec.label.empty() && !spec.description.empty());
    }
    CHECK(settings.size() == 41);
    CHECK(witty::find_setting(settings, "font_size") >= 0);
    CHECK(witty::find_setting(settings, "color15") >= 0);
    CHECK(witty::find_setting(settings, "color16") == -1);
    CHECK(witty::find_setting(settings, "map") == -1);
    return 0;
}

int test_every_default_passes_its_own_validation() {
    for (const witty::SettingSpec& spec : witty::all_settings()) {
        bool built_in = spec.default_value.empty();  // Text and Color: "built in"
        CHECK(built_in || witty::validate_setting_value(spec, spec.default_value).empty());
    }
    return 0;
}

int test_every_default_agrees_with_the_parser() {
    std::string text;
    for (const witty::SettingSpec& spec : witty::all_settings()) {
        if (!spec.default_value.empty()) {
            text += spec.key + " " + spec.default_value + "\n";
        }
    }
    witty::ParsedConfig written = witty::parse_config(text);
    witty::Config built_in;
    CHECK(written.issues.empty());
    CHECK(written.config.font_size == built_in.font_size);
    CHECK(written.config.window_width == built_in.window_width);
    CHECK(written.config.window_height == built_in.window_height);
    CHECK(written.config.padding == built_in.padding);
    CHECK(written.config.screensaver_minutes == built_in.screensaver_minutes);
    CHECK(written.config.scrollback_lines == built_in.scrollback_lines);
    CHECK(written.config.restore_session == built_in.restore_session);
    CHECK(written.config.cursor_shape == built_in.cursor_shape);
    CHECK(written.config.cursor_blink == built_in.cursor_blink);
    CHECK(written.config.alt_sends_escape == built_in.alt_sends_escape);
    CHECK(written.config.confirm_multiline_paste == built_in.confirm_multiline_paste);
    CHECK(written.config.theme.background == built_in.theme.background);
    CHECK(written.config.theme.ansi[1] == built_in.theme.ansi[1]);
    return 0;
}

int test_validation_by_kind() {
    std::vector<witty::SettingSpec> settings = witty::all_settings();
    const witty::SettingSpec& size = settings[static_cast<size_t>(witty::find_setting(settings, "font_size"))];
    CHECK(witty::validate_setting_value(size, "20").empty());
    CHECK(!witty::validate_setting_value(size, "5").empty());
    CHECK(!witty::validate_setting_value(size, "12px").empty());
    const witty::SettingSpec& blink = settings[static_cast<size_t>(witty::find_setting(settings, "cursor_blink"))];
    CHECK(witty::validate_setting_value(blink, "true").empty());
    CHECK(!witty::validate_setting_value(blink, "yes").empty());
    const witty::SettingSpec& shape = settings[static_cast<size_t>(witty::find_setting(settings, "cursor_shape"))];
    CHECK(witty::validate_setting_value(shape, "beam").empty());
    CHECK(!witty::validate_setting_value(shape, "bar").empty());
    const witty::SettingSpec& font = settings[static_cast<size_t>(witty::find_setting(settings, "font_family"))];
    CHECK(witty::validate_setting_value(font, "JetBrains Mono").empty());
    CHECK(!witty::validate_setting_value(font, "a\nmap x y").empty());
    CHECK(!witty::validate_setting_value(font, "").empty());
    const witty::SettingSpec& color = settings[static_cast<size_t>(witty::find_setting(settings, "background"))];
    CHECK(witty::validate_setting_value(color, "#102030").empty());
    CHECK(!witty::validate_setting_value(color, "102030").empty());
    return 0;
}

int test_trim_text() {
    CHECK(witty::trim_text("  a b\r\n") == "a b");
    CHECK(witty::trim_text("   ").empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_keys_are_unique_and_found() + test_every_default_passes_its_own_validation() +
                   test_every_default_agrees_with_the_parser() + test_validation_by_kind() + test_trim_text();
    return failures == 0 ? 0 : 1;
}
