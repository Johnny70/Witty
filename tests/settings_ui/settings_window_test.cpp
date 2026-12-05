// MODULE: tests/settings_ui/settings_window_test
// RESPONSIBILITY: Test the settings window with a hidden window and a temporary witty.conf: list, search, change, refuse, reset.
// DEPENDS ON: settings_ui/settings_window.h, settings_ui/settings_editor.h, settings_ui/settings_list.h
// EXPOSES: main
#include <windows.h>
#include <commctrl.h>

#include <filesystem>
#include <fstream>

#include "check.h"
#include "config/config_loader.h"
#include "config/config_saver.h"
#include "config/settings_view.h"
#include "settings_ui/settings_editor.h"
#include "settings_ui/settings_list.h"
#include "settings_ui/settings_window.h"
#include "settings_ui/theme_gallery.h"
#include "theme/builtin_themes.h"

namespace {

std::filesystem::path temp_config() {
    return std::filesystem::temp_directory_path() / "witty_settings_window_test" / "witty.conf";
}

void write_config(const std::string& text) {
    std::filesystem::create_directories(temp_config().parent_path());
    std::ofstream file(temp_config(), std::ios::binary | std::ios::trunc);
    file << text;
}

std::string read_config() {
    bool ok = false;
    return witty::read_config_text(temp_config().wstring(), ok);
}

int row_of(const witty::SettingsState& state, const std::string& key) {
    for (size_t row = 0; row < state.shown.size(); ++row) {
        if (state.specs[static_cast<size_t>(state.shown[row])].key == key) {
            return static_cast<int>(row);
        }
    }
    return -1;
}

int test_window_lists_first_category_and_changes_a_setting() {
    write_config("# mine\nfont_size 20\n");
    witty::SettingsWindow window(temp_config().wstring());
    CHECK(window.create(false));
    witty::SettingsState& state = window.state();
    CHECK(state.shown.size() == 2 && row_of(state, "font_size") == 1);
    CHECK(ListView_GetItemCount(state.list) == 2);

    witty::select_row(state, row_of(state, "font_size"));
    CHECK(witty::read_control_text(state.edit) == "20");
    CHECK(witty::apply_value(state, "24"));
    CHECK(read_config() == "# mine\nfont_size 24\n");
    CHECK(!state.message_is_error);
    return 0;
}

int test_refused_value_leaves_the_file_and_shows_an_error() {
    write_config("font_size 20\n");
    witty::SettingsWindow window(temp_config().wstring());
    CHECK(window.create(false));
    witty::SettingsState& state = window.state();
    witty::select_row(state, row_of(state, "font_size"));
    CHECK(!witty::apply_value(state, "500"));
    CHECK(state.message_is_error);
    CHECK(read_config() == "font_size 20\n");
    return 0;
}

int test_reset_removes_the_line() {
    write_config("font_size 20\npadding 3\n");
    witty::SettingsWindow window(temp_config().wstring());
    CHECK(window.create(false));
    witty::SettingsState& state = window.state();
    witty::select_row(state, row_of(state, "font_size"));
    CHECK(witty::reset_selected(state));
    CHECK(read_config() == "padding 3\n");
    CHECK(witty::read_control_text(state.edit) == "18");
    return 0;
}

int test_search_shows_matches_from_every_category_and_empty_text_resets_a_text_setting() {
    write_config("font_family Consolas\n");
    witty::SettingsWindow window(temp_config().wstring());
    CHECK(window.create(false));
    witty::SettingsState& state = window.state();
    SetWindowTextW(state.search, L"blinking");
    CHECK(state.shown.size() == 1);
    CHECK(state.specs[static_cast<size_t>(state.shown[0])].key == "cursor_blink");
    CHECK(witty::apply_value(state, "true"));
    CHECK(read_config() == "font_family Consolas\ncursor_blink true\n");

    SetWindowTextW(state.search, L"");
    witty::select_row(state, row_of(state, "font_family"));
    CHECK(witty::apply_value(state, ""));
    CHECK(read_config() == "cursor_blink true\n");
    return 0;
}

int test_change_made_elsewhere_is_picked_up() {
    write_config("padding 1\n");
    witty::SettingsWindow window(temp_config().wstring());
    CHECK(window.create(false));
    witty::SettingsState& state = window.state();
    write_config("font_size 30\n");
    witty::reload_file(state);
    witty::select_row(state, row_of(state, "font_size"));
    CHECK(witty::read_control_text(state.edit) == "30");
    return 0;
}

int test_unreadable_file_blocks_editing() {
    write_config(std::string(witty::kMaxConfigFileBytes + 1, 'x'));
    witty::SettingsWindow window(temp_config().wstring());
    CHECK(window.create(false));
    witty::SettingsState& state = window.state();
    CHECK(!state.editable);
    witty::select_row(state, 0);
    CHECK(!witty::apply_value(state, "20"));
    CHECK(state.message_is_error);
    return 0;
}

int category_position(witty::SettingCategory wanted) {
    std::vector<witty::SettingCategory> categories = witty::setting_categories();
    for (size_t position = 0; position < categories.size(); ++position) {
        if (categories[position] == wanted) {
            return static_cast<int>(position);
        }
    }
    return -1;
}

int test_theme_category_shows_a_gallery_and_a_click_saves_the_theme() {
    write_config("font_size 20\n");
    std::filesystem::path themes = temp_config().parent_path() / "themes";
    std::filesystem::create_directories(themes);
    {
        std::ofstream mine(themes / "mine.conf", std::ios::binary | std::ios::trunc);
        mine << "background #101820\n";
    }
    witty::SettingsWindow window(temp_config().wstring());
    CHECK(window.create(false));
    witty::SettingsState& state = window.state();
    CHECK(!state.gallery_visible);

    witty::show_category(state, category_position(witty::SettingCategory::Theme));
    CHECK(state.gallery_visible);
    CHECK(state.catalog.size() == witty::builtin_theme_names().size() + 1);
    CHECK(SendMessageW(state.gallery, LB_GETCOUNT, 0, 0) == static_cast<LRESULT>(state.catalog.size()));
    CHECK(SendMessageW(state.gallery, LB_GETCURSEL, 0, 0) == 0);  // campbell is in use

    SendMessageW(state.gallery, LB_SETCURSEL, state.catalog.size() - 1, 0);
    witty::handle_gallery_command(state, witty::kGalleryId, LBN_SELCHANGE);
    CHECK(read_config() == "theme mine\nfont_size 20\n");
    CHECK(!state.message_is_error);
    CHECK(witty::current_theme_name(state, state.file_text) == "mine");

    witty::show_category(state, 0);
    CHECK(!state.gallery_visible);
    std::filesystem::remove_all(themes);
    return 0;
}

}  // namespace

int main() {
    INITCOMMONCONTROLSEX controls = {sizeof(controls), ICC_LISTVIEW_CLASSES};
    CHECK(InitCommonControlsEx(&controls));
    int failures = test_window_lists_first_category_and_changes_a_setting() +
                   test_refused_value_leaves_the_file_and_shows_an_error() + test_reset_removes_the_line() +
                   test_search_shows_matches_from_every_category_and_empty_text_resets_a_text_setting() +
                   test_change_made_elsewhere_is_picked_up() + test_unreadable_file_blocks_editing() +
                   test_theme_category_shows_a_gallery_and_a_click_saves_the_theme();
    std::filesystem::remove_all(temp_config().parent_path());
    return failures == 0 ? 0 : 1;
}
