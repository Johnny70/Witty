// MODULE: settings_ui/settings_list
// RESPONSIBILITY: Implementation of the search box, category list and settings list.
// DEPENDS ON: settings_ui/settings_list.h, settings_ui/settings_editor.h, settings_ui/theme_gallery.h, text/text_encoding.h
// EXPOSES: see settings_list.h
#include "settings_ui/settings_list.h"

#include <commctrl.h>

#include "config/settings_view.h"
#include "settings_ui/settings_editor.h"
#include "settings_ui/theme_gallery.h"
#include "text/text_encoding.h"

namespace witty {

namespace {

constexpr int kNameColumnWidth = 210;
constexpr int kValueColumnWidth = 190;
constexpr int kStateColumnWidth = 170;

int scaled(const SettingsState& state, int pixels) { return MulDiv(pixels, state.dpi, 96); }

HWND create_child(SettingsState& state, DWORD extended_style, const wchar_t* class_name, DWORD style, int id) {
    return CreateWindowExW(extended_style, class_name, L"", WS_CHILD | WS_VISIBLE | style, 0, 0, 0, 0, state.window,
                           reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
}

std::string shown_value(const SettingSpec& spec, const std::string& value) {
    if (spec.kind == SettingKind::Boolean) {
        return value == "true" ? "On" : "Off";
    }
    if (value.empty()) {
        return "(automatic)";
    }
    return value;
}

std::string shown_state(const SettingSpec& spec, bool changed) {
    if (!changed) {
        return "Default";
    }
    return spec.applies_live ? "Changed" : "Changed - applies after restart";
}

void insert_column(SettingsState& state, int index, const wchar_t* title, int width) {
    LVCOLUMNW column = {};
    column.mask = LVCF_TEXT | LVCF_WIDTH;
    column.pszText = const_cast<wchar_t*>(title);
    column.cx = scaled(state, width);
    ListView_InsertColumn(state.list, index, &column);
}

void set_cell(SettingsState& state, int row, int column, const std::string& text) {
    std::wstring wide = utf16_from_utf8(text);
    ListView_SetItemText(state.list, row, column, wide.data());
}

void select_first_and_show(SettingsState& state) {
    state.selected = state.shown.empty() ? -1 : state.shown[0];
    refresh_list_rows(state);
    show_editor(state);
}

}  // namespace

void create_list_controls(SettingsState& state) {
    state.search = create_child(state, WS_EX_CLIENTEDGE, L"EDIT", WS_TABSTOP | ES_AUTOHSCROLL, kSearchId);
    SendMessageW(state.search, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"Search settings"));
    state.categories = create_child(state, WS_EX_CLIENTEDGE, L"LISTBOX",
                                    WS_TABSTOP | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, kCategoriesId);
    for (SettingCategory category : setting_categories()) {
        std::wstring title = utf16_from_utf8(category_title(category));
        SendMessageW(state.categories, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(title.c_str()));
    }
    state.list = create_child(state, WS_EX_CLIENTEDGE, WC_LISTVIEWW,
                              WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS, kListId);
    ListView_SetExtendedListViewStyle(state.list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    insert_column(state, 0, L"Setting", kNameColumnWidth);
    insert_column(state, 1, L"Value", kValueColumnWidth);
    insert_column(state, 2, L"State", kStateColumnWidth);
}

void show_category(SettingsState& state, int position) {
    std::vector<SettingCategory> categories = setting_categories();
    SettingCategory category = categories[static_cast<size_t>(position)];
    state.shown = settings_in_category(state.specs, category);
    if (category == SettingCategory::Theme) {
        show_theme_gallery(state);  // pictures of the themes instead of a list with one row
        return;
    }
    hide_theme_gallery(state);
    select_first_and_show(state);
}

void show_search_results(SettingsState& state) {
    std::string query = read_control_text(state.search);
    if (query.empty()) {
        LRESULT position = SendMessageW(state.categories, LB_GETCURSEL, 0, 0);
        if (position == LB_ERR) {
            position = 0;
            SendMessageW(state.categories, LB_SETCURSEL, 0, 0);
        }
        show_category(state, static_cast<int>(position));
        return;
    }
    SendMessageW(state.categories, LB_SETCURSEL, static_cast<WPARAM>(-1), 0);
    hide_theme_gallery(state);
    state.shown = settings_matching(state.specs, query);
    select_first_and_show(state);
    if (state.shown.empty()) {
        set_message(state, "No setting matches \"" + query + "\".", false);
    }
}

void refresh_list_rows(SettingsState& state) {
    UpdateGuard guard(state);
    ListView_DeleteAllItems(state.list);
    int selected_row = -1;
    for (size_t row = 0; row < state.shown.size(); ++row) {
        int spec_index = state.shown[row];
        const SettingSpec& spec = state.specs[static_cast<size_t>(spec_index)];
        std::wstring label = utf16_from_utf8(spec.label);
        LVITEMW item = {};
        item.mask = LVIF_TEXT;
        item.iItem = static_cast<int>(row);
        item.pszText = label.data();
        ListView_InsertItem(state.list, &item);
        set_cell(state, static_cast<int>(row), 1, shown_value(spec, setting_value_text(state.specs, spec_index, state.file_text)));
        set_cell(state, static_cast<int>(row), 2, shown_state(spec, setting_is_changed(spec.key, state.file_text)));
        if (spec_index == state.selected) {
            selected_row = static_cast<int>(row);
        }
    }
    if (selected_row >= 0) {
        ListView_SetItemState(state.list, selected_row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }
}

void select_row(SettingsState& state, int row) {
    if (row < 0 || row >= static_cast<int>(state.shown.size())) {
        return;
    }
    state.selected = state.shown[static_cast<size_t>(row)];
    show_editor(state);
}

}  // namespace witty
