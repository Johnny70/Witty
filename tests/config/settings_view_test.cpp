// MODULE: tests/config/settings_view_test
// RESPONSIBILITY: Test categories, search and the shown value of each setting.
// DEPENDS ON: config/settings_view.h
// EXPOSES: main
#include "check.h"
#include "config/settings_view.h"

namespace {

int index_of(const std::vector<witty::SettingSpec>& settings, const std::string& key) {
    return witty::find_setting(settings, key);
}

int test_every_setting_is_in_exactly_one_listed_category() {
    std::vector<witty::SettingSpec> settings = witty::all_settings();
    size_t total = 0;
    for (witty::SettingCategory category : witty::setting_categories()) {
        CHECK(!witty::category_title(category).empty());
        total += witty::settings_in_category(settings, category).size();
    }
    CHECK(total == settings.size());
    CHECK(witty::settings_in_category(settings, witty::SettingCategory::Colors).size() == 21);
    return 0;
}

int test_search_matches_key_label_and_description_without_case() {
    std::vector<witty::SettingSpec> settings = witty::all_settings();
    CHECK(witty::settings_matching(settings, "").size() == settings.size());
    std::vector<int> font = witty::settings_matching(settings, "FONT");
    CHECK(!font.empty() && font[0] == index_of(settings, "font_family"));
    std::vector<int> blink = witty::settings_matching(settings, "blinking cursor");
    CHECK(blink.size() == 1 && blink[0] == index_of(settings, "cursor_blink"));
    CHECK(witty::settings_matching(settings, "zzzz").empty());
    return 0;
}

int test_value_is_default_unless_the_file_sets_a_valid_one() {
    std::vector<witty::SettingSpec> settings = witty::all_settings();
    int size = index_of(settings, "font_size");
    CHECK(witty::setting_value_text(settings, size, "") == "18");
    CHECK(witty::setting_value_text(settings, size, "font_size 24\n") == "24");
    CHECK(witty::setting_value_text(settings, size, "font_size 24\nfont_size 5\n") == "24");
    CHECK(witty::setting_value_text(settings, size, "font_size 24\nfont_size 30\n") == "30");
    CHECK(witty::setting_value_text(settings, index_of(settings, "font_family"), "").empty());
    return 0;
}

int test_color_value_follows_theme_and_color_lines() {
    std::vector<witty::SettingSpec> settings = witty::all_settings();
    int background = index_of(settings, "background");
    CHECK(witty::setting_value_text(settings, background, "") == "#0c0c0c");
    CHECK(witty::setting_value_text(settings, background, "background #102030\n") == "#102030");
    CHECK(witty::setting_value_text(settings, background, "theme dracula\n") != "#0c0c0c");
    CHECK(witty::setting_value_text(settings, index_of(settings, "cursor_color"), "").empty());
    return 0;
}

int test_changed_means_a_line_sets_the_key() {
    CHECK(witty::setting_is_changed("padding", "# x\npadding 3\n"));
    CHECK(witty::setting_is_changed("padding", "padding nonsense\n"));
    CHECK(!witty::setting_is_changed("padding", "# padding 3\nfont_size 20\n"));
    return 0;
}

}  // namespace

int main() {
    int failures = test_every_setting_is_in_exactly_one_listed_category() +
                   test_search_matches_key_label_and_description_without_case() +
                   test_value_is_default_unless_the_file_sets_a_valid_one() +
                   test_color_value_follows_theme_and_color_lines() + test_changed_means_a_line_sets_the_key();
    return failures == 0 ? 0 : 1;
}
