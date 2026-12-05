// MODULE: tests/config/custom_themes_test
// RESPONSIBILITY: Test the user's own theme files: parsing one file, loading the folder and picking one by name in witty.conf.
// DEPENDS ON: config/custom_themes.h, config/theme_catalog.h, config/config_loader.h, config/config_parser.h
// EXPOSES: main
#include <filesystem>
#include <fstream>
#include <string>

#include "check.h"
#include "config/config_loader.h"
#include "config/config_parser.h"
#include "config/custom_themes.h"
#include "config/theme_catalog.h"
#include "theme/builtin_themes.h"

namespace {

std::filesystem::path fresh_folder(const std::string& name) {
    std::filesystem::path folder = std::filesystem::temp_directory_path() / name;
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder / "themes");
    return folder;
}

void write_file(const std::filesystem::path& path, const std::string& text) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file << text;
}

int test_a_theme_file_sets_colors() {
    witty::CustomThemeParse parsed = witty::parse_custom_theme("# mine\nbackground #101820\ncolor1 #ff0000\ncursor_color #ffffff\n");
    CHECK(parsed.problems.empty());
    CHECK(parsed.theme.background == (witty::Rgb{16, 24, 32}));
    CHECK(parsed.theme.ansi[1] == (witty::Rgb{255, 0, 0}));
    CHECK(parsed.theme.cursor.value() == (witty::Rgb{255, 255, 255}));
    CHECK(parsed.theme.ansi[2] == witty::default_theme().ansi[2]);
    return 0;
}

int test_a_theme_file_can_start_from_a_built_in_theme() {
    witty::CustomThemeParse parsed = witty::parse_custom_theme("theme dracula\ncolor1 #010203\n");
    CHECK(parsed.problems.empty());
    CHECK(parsed.theme.background == witty::builtin_theme("dracula").value().background);
    CHECK(parsed.theme.ansi[1] == (witty::Rgb{1, 2, 3}));
    return 0;
}

int test_a_theme_file_can_set_effect_and_border() {
    witty::CustomThemeParse parsed = witty::parse_custom_theme(
        "theme dracula\nscreen_effect crt\neffect_strength 80\nborder_percent 4\nborder_color #ffffff\n");
    CHECK(parsed.problems.empty());
    CHECK(parsed.theme.effect == witty::ScreenEffect::Crt);
    CHECK(parsed.theme.effect_strength == 80);
    CHECK(parsed.theme.border == (witty::Rgb{255, 255, 255}));
    CHECK(parsed.theme.border_share > 0.039f && parsed.theme.border_share < 0.041f);
    witty::CustomThemeParse late = witty::parse_custom_theme("color1 #ff0000\ntheme dracula\n");
    CHECK(late.problems.size() == 1);  // the base theme must come first
    return 0;
}

int test_a_theme_file_rejects_other_keys_and_bad_values() {
    witty::CustomThemeParse parsed = witty::parse_custom_theme(
        "font_size 30\nbackground red\ncolor1 #ff0000\ntheme dracula\ntheme nothing\nmap ctrl+x new_tab\n");
    CHECK(parsed.problems.size() == 5);
    CHECK(parsed.problems[0].find("line 1") == 0);
    CHECK(parsed.theme.ansi[1] == (witty::Rgb{255, 0, 0}));
    CHECK(parsed.theme.background == witty::default_theme().background);
    return 0;
}

int test_folder_loads_valid_themes_sorted_and_skips_the_rest() {
    std::filesystem::path root = fresh_folder("witty_custom_themes_load");
    std::filesystem::path themes = root / "themes";
    write_file(themes / "zebra.conf", "background #000001\n");
    write_file(themes / "My Night.conf", "background #000002\n");
    write_file(themes / "dracula.conf", "background #000003\n");
    write_file(themes / "bad_name.conf", "background #000004\n");
    write_file(themes / "notes.txt", "background #000005\n");
    write_file(themes / "huge.conf", std::string(witty::kMaxCustomThemeBytes + 1, '#'));
    std::vector<witty::CustomTheme> loaded = witty::load_custom_themes(themes.wstring());
    std::filesystem::remove_all(root);
    CHECK(loaded.size() == 2);
    CHECK(loaded[0].name == "My Night" && loaded[0].theme.background == (witty::Rgb{0, 0, 2}));
    CHECK(loaded[1].name == "zebra");
    return 0;
}

int test_missing_folder_gives_no_themes() {
    CHECK(witty::load_custom_themes(L"C:\\witty_no_such_folder\\themes").empty());
    CHECK(witty::load_custom_themes(L"").empty());
    return 0;
}

int test_themes_folder_lies_beside_witty_conf() {
    std::filesystem::path folder = std::filesystem::path("users") / "a" / "Witty";
    CHECK(witty::themes_folder_for(folder / "witty.conf") == folder / "themes");
    CHECK(witty::themes_folder_for(L"").empty());
    return 0;
}

int test_catalog_lists_built_in_themes_first_and_finds_by_name() {
    witty::CustomTheme mine = {"mine", witty::default_theme()};
    mine.theme.background = {9, 9, 9};
    std::vector<witty::CatalogTheme> catalog = witty::build_theme_catalog({mine});
    CHECK(catalog.size() == witty::builtin_theme_names().size() + 1);
    CHECK(catalog.front().name == "campbell" && !catalog.front().is_custom);
    CHECK(catalog.back().name == "mine" && catalog.back().is_custom);
    CHECK(witty::find_catalog_theme(catalog, "mine").value().background == (witty::Rgb{9, 9, 9}));
    CHECK(!witty::find_catalog_theme(catalog, "Mine").has_value());
    return 0;
}

int test_witty_conf_can_name_a_custom_theme() {
    std::filesystem::path root = fresh_folder("witty_custom_themes_conf");
    write_file(root / "themes" / "mine.conf", "background #101820\n");
    write_file(root / "witty.conf", "theme mine\ncolor1 #ff0000\n");
    witty::Config config = witty::load_config_file((root / "witty.conf").wstring());
    std::filesystem::remove_all(root);
    CHECK(config.theme.background == (witty::Rgb{16, 24, 32}));
    CHECK(config.theme.ansi[1] == (witty::Rgb{255, 0, 0}));
    return 0;
}

int test_unknown_theme_name_is_an_issue_that_lists_the_known_ones() {
    witty::ParsedConfig parsed = witty::parse_config("theme mine\n", {});
    CHECK(parsed.issues.size() == 1 && parsed.issues[0].message.find("unknown theme: mine") == 0);
    CHECK(parsed.issues[0].message.find("dracula") != std::string::npos);
    CHECK(parsed.config.theme.background == witty::default_theme().background);
    witty::ParsedConfig named = witty::parse_config("theme mine\n", {{"mine", witty::builtin_theme("nord").value()}});
    CHECK(named.issues.empty() && named.config.theme.background == witty::builtin_theme("nord").value().background);
    return 0;
}

}  // namespace

int main() {
    int failures = test_a_theme_file_sets_colors() + test_a_theme_file_can_set_effect_and_border() + test_a_theme_file_can_start_from_a_built_in_theme() +
                   test_a_theme_file_rejects_other_keys_and_bad_values() +
                   test_folder_loads_valid_themes_sorted_and_skips_the_rest() + test_missing_folder_gives_no_themes() +
                   test_themes_folder_lies_beside_witty_conf() +
                   test_catalog_lists_built_in_themes_first_and_finds_by_name() +
                   test_witty_conf_can_name_a_custom_theme() +
                   test_unknown_theme_name_is_an_issue_that_lists_the_known_ones();
    return failures == 0 ? 0 : 1;
}
