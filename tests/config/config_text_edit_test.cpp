// MODULE: tests/config/config_text_edit_test
// RESPONSIBILITY: Test changing and removing single settings in witty.conf text.
// DEPENDS ON: config/config_text_edit.h, config/config_line.h
// EXPOSES: main
#include "check.h"
#include "config/config_line.h"
#include "config/config_text_edit.h"

namespace {

int test_split_config_line_forms() {
    witty::ConfigLine spaced = witty::split_config_line("font_size   22\r");
    CHECK(spaced.is_setting && spaced.key == "font_size" && spaced.value == "22");
    witty::ConfigLine equals = witty::split_config_line("font_size = 22");
    CHECK(equals.key == "font_size" && equals.value == "22");
    witty::ConfigLine tight = witty::split_config_line("font_size=22");
    CHECK(tight.key == "font_size" && tight.value == "22");
    witty::ConfigLine bare = witty::split_config_line("padding");
    CHECK(bare.is_setting && bare.value.empty());
    CHECK(!witty::split_config_line("# comment").is_setting);
    CHECK(!witty::split_config_line("   ").is_setting);
    return 0;
}

int test_existing_line_is_replaced_in_place_and_comments_stay() {
    std::string text = "# my file\nfont_size 20\n\npadding 4\n";
    witty::TextEdit edit = witty::with_setting_value(text, "font_size", "24");
    CHECK(edit.error.empty());
    CHECK(edit.text == "# my file\nfont_size 24\n\npadding 4\n");
    return 0;
}

int test_last_duplicate_is_the_one_replaced() {
    witty::TextEdit edit = witty::with_setting_value("padding 1\npadding 2\n", "padding", "9");
    CHECK(edit.text == "padding 1\npadding 9\n");
    return 0;
}

int test_new_setting_is_appended_but_theme_goes_first() {
    witty::TextEdit appended = witty::with_setting_value("padding 4\n", "cursor_blink", "true");
    CHECK(appended.text == "padding 4\ncursor_blink true\n");
    witty::TextEdit theme = witty::with_setting_value("background #000000\n", "theme", "dracula");
    CHECK(theme.text == "theme dracula\nbackground #000000\n");
    witty::TextEdit from_empty = witty::with_setting_value("", "padding", "3");
    CHECK(from_empty.text == "padding 3\n");
    return 0;
}

int test_line_ending_style_is_kept() {
    witty::TextEdit edit = witty::with_setting_value("padding 4\r\nfont_size 20\r\n", "padding", "5");
    CHECK(edit.text == "padding 5\r\nfont_size 20\r\n");
    return 0;
}

int test_bad_key_or_value_changes_nothing() {
    std::string text = "padding 4\n";
    witty::TextEdit unknown = witty::with_setting_value(text, "no_such_key", "1");
    CHECK(!unknown.error.empty() && unknown.text == text);
    witty::TextEdit out_of_range = witty::with_setting_value(text, "padding", "500");
    CHECK(!out_of_range.error.empty() && out_of_range.text == text);
    witty::TextEdit injection = witty::with_setting_value(text, "font_family", "A\nmap ctrl+c none");
    CHECK(!injection.error.empty() && injection.text == text);
    witty::TextEdit map_line = witty::with_setting_value(text, "map", "ctrl+shift+y new_tab");
    CHECK(!map_line.error.empty());
    return 0;
}

int test_without_setting_removes_all_its_lines() {
    witty::TextEdit edit = witty::without_setting("# c\npadding 1\nfont_size 20\npadding 2\n", "padding");
    CHECK(edit.error.empty() && edit.text == "# c\nfont_size 20\n");
    std::string untouched = "font_size 20";
    witty::TextEdit nothing = witty::without_setting(untouched, "padding");
    CHECK(nothing.error.empty() && nothing.text == untouched);
    CHECK(!witty::without_setting("", "bogus").error.empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_split_config_line_forms() + test_existing_line_is_replaced_in_place_and_comments_stay() +
                   test_last_duplicate_is_the_one_replaced() + test_new_setting_is_appended_but_theme_goes_first() +
                   test_line_ending_style_is_kept() + test_bad_key_or_value_changes_nothing() +
                   test_without_setting_removes_all_its_lines();
    return failures == 0 ? 0 : 1;
}
