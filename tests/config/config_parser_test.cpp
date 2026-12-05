// MODULE: tests/config/config_parser_test
// RESPONSIBILITY: Test parsing and validation of witty.conf text.
// DEPENDS ON: config/config_parser.h
// EXPOSES: main
#include "check.h"
#include "config/config_parser.h"

namespace {

int test_empty_text_gives_defaults() {
    witty::ParsedConfig parsed = witty::parse_config("");
    CHECK(parsed.issues.empty());
    CHECK(parsed.config.font_size == 18.0f && parsed.config.scrollback_lines == 10000);
    CHECK(parsed.config.font_family.empty());
    return 0;
}

int test_all_keys_are_read() {
    witty::ParsedConfig parsed = witty::parse_config(
        "# my settings\n"
        "\n"
        "font_family   JetBrains Mono\n"
        "font_size 22\r\n"
        "scrollback_lines\t5000\n"
        "window_width 1200\n"
        "window_height 700\n"
        "restore_session true\n");
    CHECK(parsed.issues.empty());
    CHECK(parsed.config.restore_session);
    CHECK(parsed.config.font_family == "JetBrains Mono");
    CHECK(parsed.config.font_size == 22.0f);
    CHECK(parsed.config.scrollback_lines == 5000);
    CHECK(parsed.config.window_width == 1200 && parsed.config.window_height == 700);
    return 0;
}

int test_bad_lines_are_reported_and_skipped() {
    witty::ParsedConfig parsed = witty::parse_config(
        "font_size abc\n"
        "font_size 500\n"
        "scrollback_lines 5\n"
        "no_such_key 1\n"
        "window_width\n"
        "font_family evil\\path\n"
        "window_height 800\n");
    CHECK(parsed.issues.size() == 6);
    CHECK(parsed.issues[0].line == 1 && parsed.issues[5].line == 6);
    CHECK(parsed.config.font_size == 18.0f);
    CHECK(parsed.config.scrollback_lines == 10000);
    CHECK(parsed.config.font_family.empty());
    CHECK(parsed.config.window_height == 800);  // valid lines still apply
    return 0;
}

int test_trailing_garbage_in_number_is_rejected() {
    witty::ParsedConfig parsed = witty::parse_config("font_size 12px\n");
    CHECK(parsed.issues.size() == 1);
    CHECK(parsed.config.font_size == 18.0f);
    return 0;
}

int test_restore_session_needs_true_or_false() {
    CHECK(!witty::parse_config("").config.restore_session);
    witty::ParsedConfig parsed = witty::parse_config("restore_session yes\nrestore_session false\n");
    CHECK(parsed.issues.size() == 1 && parsed.issues[0].line == 1 && !parsed.config.restore_session);
    return 0;
}

int test_equals_sign_is_accepted() {
    witty::ParsedConfig parsed = witty::parse_config(
        "font_size = 22\n"
        "window_width=1100\n"
        "font_family = JetBrains Mono\n");
    CHECK(parsed.issues.empty());
    CHECK(parsed.config.font_size == 22.0f);
    CHECK(parsed.config.window_width == 1100);
    CHECK(parsed.config.font_family == "JetBrains Mono");
    return 0;
}

int test_cursor_and_padding_keys() {
    witty::ParsedConfig defaults = witty::parse_config("");
    CHECK(defaults.config.cursor_shape == witty::CursorShape::Block && !defaults.config.cursor_blink && defaults.config.padding == 0);
    witty::ParsedConfig parsed = witty::parse_config("cursor_shape beam\ncursor_blink true\npadding 8\n");
    CHECK(parsed.issues.empty());
    CHECK(parsed.config.cursor_shape == witty::CursorShape::Bar && parsed.config.cursor_blink && parsed.config.padding == 8);
    witty::ParsedConfig underline = witty::parse_config("cursor_shape underline\n");
    CHECK(underline.config.cursor_shape == witty::CursorShape::Underline);
    witty::ParsedConfig bad = witty::parse_config("cursor_shape bar\ncursor_blink yes\npadding -1\npadding 101\n");
    CHECK(bad.issues.size() == 4);
    CHECK(bad.config.cursor_shape == witty::CursorShape::Block && bad.config.padding == 0);
    return 0;
}

int test_input_keys_default_to_on_and_need_true_or_false() {
    witty::Config defaults = witty::parse_config("").config;
    CHECK(defaults.alt_sends_escape && defaults.confirm_multiline_paste);
    witty::ParsedConfig parsed = witty::parse_config("alt_sends_escape false\nconfirm_multiline_paste false\n");
    CHECK(parsed.issues.empty() && !parsed.config.alt_sends_escape && !parsed.config.confirm_multiline_paste);
    witty::ParsedConfig bad = witty::parse_config("alt_sends_escape 1\nconfirm_multiline_paste maybe\n");
    CHECK(bad.issues.size() == 2 && bad.config.alt_sends_escape && bad.config.confirm_multiline_paste);
    return 0;
}

int test_startup_screen_defaults_to_first_time_and_reads_all_values() {
    CHECK(witty::parse_config("").config.startup_screen == witty::StartupScreen::FirstTime);
    CHECK(witty::parse_config("startup_screen always\n").config.startup_screen == witty::StartupScreen::Always);
    CHECK(witty::parse_config("startup_screen never\n").config.startup_screen == witty::StartupScreen::Never);
    CHECK(witty::parse_config("startup_screen first_time\n").config.startup_screen == witty::StartupScreen::FirstTime);
    return 0;
}

int test_startup_screen_rejects_unknown_values() {
    witty::ParsedConfig bad = witty::parse_config("startup_screen sometimes\n");
    CHECK(bad.issues.size() == 1 && bad.config.startup_screen == witty::StartupScreen::FirstTime);
    return 0;
}

int test_update_url_must_be_a_plain_https_address() {
    CHECK(witty::parse_config("").config.update_url == witty::kDefaultUpdateUrl);
    CHECK(witty::parse_config("").config.check_for_updates);
    CHECK(!witty::parse_config("check_for_updates false\n").config.check_for_updates);
    CHECK(witty::parse_config("update_url https://example.com/v.json\n").config.update_url == "https://example.com/v.json");
    witty::ParsedConfig plain_http = witty::parse_config("update_url http://example.com/v.json\n");
    CHECK(plain_http.issues.size() == 1 && plain_http.config.update_url == witty::kDefaultUpdateUrl);
    return 0;
}

}  // namespace

int main() {
    int failures = test_empty_text_gives_defaults() + test_all_keys_are_read() +
                   test_bad_lines_are_reported_and_skipped() +
                   test_trailing_garbage_in_number_is_rejected() + test_equals_sign_is_accepted() +
                   test_restore_session_needs_true_or_false() + test_cursor_and_padding_keys() +
                   test_input_keys_default_to_on_and_need_true_or_false() +
                   test_startup_screen_defaults_to_first_time_and_reads_all_values() +
                   test_startup_screen_rejects_unknown_values() +
                   test_update_url_must_be_a_plain_https_address();
    return failures == 0 ? 0 : 1;
}
