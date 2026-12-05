// MODULE: settings_ui/theme_gallery
// RESPONSIBILITY: Implementation of the theme gallery (data, picking, folder button; the cards are drawn by theme_card).
// DEPENDS ON: settings_ui/theme_gallery.h, settings_ui/settings_layout.h, config/settings_view.h, log/log.h, text/text_encoding.h
// EXPOSES: see theme_gallery.h
#include "settings_ui/theme_gallery.h"

#include <shellapi.h>
#include <uxtheme.h>

#include <filesystem>
#include <system_error>

#include "config/custom_themes.h"
#include "config/settings_view.h"
#include "log/log.h"
#include "settings_ui/settings_editor.h"
#include "settings_ui/settings_layout.h"
#include "text/text_encoding.h"

namespace witty {

namespace {

constexpr char kDefaultThemeName[] = "campbell";

HWND create_gallery_child(SettingsState& state, DWORD extended_style, const wchar_t* class_name, DWORD style, int id) {
    return CreateWindowExW(extended_style, class_name, L"", WS_CHILD | style, 0, 0, 0, 0, state.window,
                           reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
}

int theme_setting_index(const SettingsState& state) { return find_setting(state.specs, "theme"); }

void relayout_window(SettingsState& state) {
    RECT client = {};
    GetClientRect(state.window, &client);
    layout_controls(state, client.right, client.bottom);
}

// How many color lines of witty.conf still change the picked theme.
int own_color_lines(const SettingsState& state) {
    int count = 0;
    for (const SettingSpec& spec : state.specs) {
        if (spec.kind == SettingKind::Color && setting_is_changed(spec.key, state.file_text)) {
            ++count;
        }
    }
    return count;
}

void choose_card(SettingsState& state) {
    LRESULT position = SendMessageW(state.gallery, LB_GETCURSEL, 0, 0);
    if (position == LB_ERR || static_cast<size_t>(position) >= state.catalog.size()) {
        return;
    }
    state.selected = theme_setting_index(state);
    if (!apply_value(state, state.catalog[static_cast<size_t>(position)].name)) {
        refresh_theme_gallery(state);  // the file did not change: show the theme that is really in use
        return;
    }
    int overriding = own_color_lines(state);
    if (overriding > 0) {
        set_message(state, "Saved. " + std::to_string(overriding) +
                               " color line(s) of your own in witty.conf still change this theme (see Colors).", false);
    }
}

void open_themes_folder(SettingsState& state) {
    std::wstring folder = themes_folder_for(state.config_path);
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    if (folder.empty() || error) {
        log_error("theme_gallery", "themes folder could not be created: " + error.message());
        set_message(state, "The themes folder could not be created (see the log).", true);
        return;
    }
    HINSTANCE opened = ShellExecuteW(state.window, L"open", folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(opened) <= 32) {
        log_error("theme_gallery", "themes folder could not be opened, code " +
                                       std::to_string(reinterpret_cast<INT_PTR>(opened)));
        set_message(state, "The themes folder could not be opened (see the log).", true);
    }
}

}  // namespace

void create_theme_gallery(SettingsState& state) {
    state.gallery = create_gallery_child(state, WS_EX_CLIENTEDGE, L"LISTBOX",
                                         WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_NOINTEGRALHEIGHT,
                                         kGalleryId);
    // Classic scroll bar (wide, always visible): the thin auto-hiding one is easy to miss and hides themes below the fold.
    SetWindowTheme(state.gallery, L"", L"");
    state.themes_hint = create_gallery_child(state, 0, L"STATIC", SS_LEFT, 0);
    SetWindowTextW(state.themes_hint,
                   L"Make your own theme: save a .conf file in the themes folder (the same color lines as witty.conf, "
                   L"for example \"background #101820\"; the file name is the theme name). It shows up here.");
    state.themes_folder_button = create_gallery_child(state, 0, L"BUTTON", WS_TABSTOP | BS_PUSHBUTTON, kThemesFolderId);
    SetWindowTextW(state.themes_folder_button, L"Open themes folder");
}

std::string current_theme_name(const SettingsState& state, const std::string& file_text) {
    int index = theme_setting_index(state);
    std::string named = setting_value_text(state.specs, index, file_text);
    return find_catalog_theme(state.catalog, named).has_value() ? named : kDefaultThemeName;
}

void refresh_theme_gallery(SettingsState& state) {
    if (!state.gallery_visible) {
        return;
    }
    UpdateGuard guard(state);
    state.catalog = build_theme_catalog(load_custom_themes(themes_folder_for(state.config_path)));
    SendMessageW(state.gallery, LB_RESETCONTENT, 0, 0);
    std::string in_use = current_theme_name(state, state.file_text);
    int selected_position = -1;
    for (size_t position = 0; position < state.catalog.size(); ++position) {
        SendMessageW(state.gallery, LB_ADDSTRING, 0,
                     reinterpret_cast<LPARAM>(utf16_from_utf8(state.catalog[position].name).c_str()));
        if (state.catalog[position].name == in_use) {
            selected_position = static_cast<int>(position);
        }
    }
    SendMessageW(state.gallery, LB_SETCURSEL, static_cast<WPARAM>(selected_position), 0);
    EnableWindow(state.gallery, state.editable ? TRUE : FALSE);
}

void show_theme_gallery(SettingsState& state) {
    state.gallery_visible = true;
    state.selected = theme_setting_index(state);
    for (HWND hidden : {state.list, state.title, state.description, state.reset}) {
        ShowWindow(hidden, SW_HIDE);
    }
    for (HWND shown : {state.gallery, state.themes_hint, state.themes_folder_button}) {
        ShowWindow(shown, SW_SHOW);
    }
    show_editor(state);
    refresh_theme_gallery(state);
    relayout_window(state);
}

void hide_theme_gallery(SettingsState& state) {
    if (!state.gallery_visible) {
        return;
    }
    state.gallery_visible = false;
    for (HWND hidden : {state.gallery, state.themes_hint, state.themes_folder_button}) {
        ShowWindow(hidden, SW_HIDE);
    }
    for (HWND shown : {state.list, state.title, state.description, state.reset}) {
        ShowWindow(shown, SW_SHOW);
    }
    relayout_window(state);
}

void handle_gallery_command(SettingsState& state, int control_id, int code) {
    if (control_id == kGalleryId && code == LBN_SELCHANGE) {
        choose_card(state);
    } else if (control_id == kThemesFolderId && code == BN_CLICKED) {
        open_themes_folder(state);
    }
}

}  // namespace witty
