// MODULE: settings_ui/settings_editor
// RESPONSIBILITY: Implementation of the editor panel of the settings window.
// DEPENDS ON: settings_ui/settings_editor.h, settings_ui/settings_list.h, settings_ui/theme_gallery.h, text/text_encoding.h
// EXPOSES: see settings_editor.h
#include "settings_ui/settings_editor.h"

#include <commctrl.h>
#include <commdlg.h>

#include "config/config_saver.h"
#include "config/config_text_edit.h"
#include "config/settings_view.h"
#include "settings_ui/settings_list.h"
#include "settings_ui/theme_gallery.h"
#include "text/text_encoding.h"
#include "theme/hex_color.h"

namespace witty {

namespace {

HWND create_child(SettingsState& state, DWORD extended_style, const wchar_t* class_name, DWORD style, int id,
                  bool visible) {
    DWORD visibility = visible ? WS_VISIBLE : 0;
    return CreateWindowExW(extended_style, class_name, L"", WS_CHILD | visibility | style, 0, 0, 0, 0, state.window,
                           reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
}

void set_text(HWND control, const std::string& text) { SetWindowTextW(control, utf16_from_utf8(text).c_str()); }

std::string applies_note(const SettingSpec& spec) {
    return spec.applies_live ? "Takes effect at once in open Witty windows."
                             : "Takes effect the next time Witty starts.";
}

void show_value_control(SettingsState& state, const SettingSpec& spec, const std::string& value) {
    if (spec.kind == SettingKind::Boolean) {
        SendMessageW(state.checkbox, BM_SETCHECK, value == "true" ? BST_CHECKED : BST_UNCHECKED, 0);
        ShowWindow(state.checkbox, SW_SHOW);
    } else if (spec.kind == SettingKind::Choice) {
        SendMessageW(state.choice, CB_RESETCONTENT, 0, 0);
        for (const std::string& choice : spec.choices) {
            SendMessageW(state.choice, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(utf16_from_utf8(choice).c_str()));
        }
        std::wstring current = utf16_from_utf8(value);
        SendMessageW(state.choice, CB_SELECTSTRING, static_cast<WPARAM>(-1), reinterpret_cast<LPARAM>(current.c_str()));
        ShowWindow(state.choice, SW_SHOW);
    } else {
        set_text(state.edit, value);
        std::wstring hint = spec.kind == SettingKind::Color ? L"automatic (empty resets)" : L"built in (empty resets)";
        SendMessageW(state.edit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(hint.c_str()));
        ShowWindow(state.edit, SW_SHOW);
        if (spec.kind == SettingKind::Color) {
            ShowWindow(state.swatch, SW_SHOW);
            InvalidateRect(state.swatch, nullptr, TRUE);
        }
    }
}

// Saves the edited text; returns true when witty.conf now holds it.
bool commit(SettingsState& state, const TextEdit& edit) {
    if (!edit.error.empty()) {
        set_message(state, "Not saved: " + edit.error, true);
        return false;
    }
    if (!save_config_text(state.config_path, edit.text)) {
        set_message(state, "Not saved: witty.conf could not be written (see the log).", true);
        return false;
    }
    state.file_text = edit.text;
    state.watcher.changed();  // our own save is not news
    refresh_list_rows(state);
    show_editor(state);
    const SettingSpec& spec = state.specs[static_cast<size_t>(state.selected)];
    set_message(state, "Saved. " + applies_note(spec), false);
    return true;
}

void pick_color(SettingsState& state) {
    Rgb current = {0, 0, 0};
    parse_hex_color(read_control_text(state.edit), current);
    COLORREF custom_colors[16] = {};
    CHOOSECOLORW dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = state.window;
    dialog.rgbResult = RGB(current.red, current.green, current.blue);
    dialog.lpCustColors = custom_colors;
    dialog.Flags = CC_RGBINIT | CC_FULLOPEN;
    if (!ChooseColorW(&dialog)) {
        return;  // cancelled
    }
    Rgb chosen = {GetRValue(dialog.rgbResult), GetGValue(dialog.rgbResult), GetBValue(dialog.rgbResult)};
    apply_value(state, format_hex_color(chosen));
}

}  // namespace

void create_editor_controls(SettingsState& state) {
    state.title = create_child(state, 0, L"STATIC", SS_LEFT, 0, true);
    state.description = create_child(state, 0, L"STATIC", SS_LEFT, 0, true);
    state.checkbox = create_child(state, 0, L"BUTTON", WS_TABSTOP | BS_AUTOCHECKBOX, kCheckboxId, false);
    SetWindowTextW(state.checkbox, L"On");
    state.choice = create_child(state, 0, L"COMBOBOX", WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, kChoiceId, false);
    state.edit = create_child(state, WS_EX_CLIENTEDGE, L"EDIT", WS_TABSTOP | ES_AUTOHSCROLL, kEditId, false);
    state.swatch = create_child(state, 0, L"BUTTON", WS_TABSTOP | BS_OWNERDRAW, kSwatchId, false);
    state.reset = create_child(state, 0, L"BUTTON", WS_TABSTOP | BS_PUSHBUTTON, kResetId, true);
    SetWindowTextW(state.reset, L"Reset to default");
    state.message = create_child(state, 0, L"STATIC", SS_LEFT, 0, true);
}

void show_editor(SettingsState& state) {
    UpdateGuard guard(state);
    for (HWND control : {state.checkbox, state.choice, state.edit, state.swatch}) {
        ShowWindow(control, SW_HIDE);
    }
    if (state.selected < 0) {
        set_text(state.title, "");
        set_text(state.description, "");
        EnableWindow(state.reset, FALSE);
        set_message(state, "", false);
        return;
    }
    if (state.gallery_visible) {
        set_message(state, state.editable ? "Click a theme to use it (scroll down for more). It takes effect at once in open Witty windows."
                                          : "witty.conf could not be read, so the theme cannot be changed (see the log).",
                    !state.editable);
        return;
    }
    const SettingSpec& spec = state.specs[static_cast<size_t>(state.selected)];
    set_text(state.title, spec.label);
    set_text(state.description, spec.description + "  (" + spec.key + ")");
    show_value_control(state, spec, setting_value_text(state.specs, state.selected, state.file_text));
    for (HWND control : {state.checkbox, state.choice, state.edit, state.swatch}) {
        EnableWindow(control, state.editable ? TRUE : FALSE);
    }
    EnableWindow(state.reset, state.editable && setting_is_changed(spec.key, state.file_text) ? TRUE : FALSE);
    if (state.editable) {
        set_message(state, applies_note(spec), false);
    } else {
        set_message(state, "witty.conf could not be read, so settings cannot be changed (see the log).", true);
    }
}

bool apply_value(SettingsState& state, const std::string& text) {
    if (!state.editable || state.selected < 0) {
        return false;
    }
    const SettingSpec& spec = state.specs[static_cast<size_t>(state.selected)];
    bool empty_means_reset = spec.kind == SettingKind::Text || spec.kind == SettingKind::Color;
    if (text.empty() && empty_means_reset) {
        return reset_selected(state);
    }
    return commit(state, with_setting_value(state.file_text, spec.key, text));
}

bool reset_selected(SettingsState& state) {
    if (!state.editable || state.selected < 0) {
        return false;
    }
    return commit(state, without_setting(state.file_text, state.specs[static_cast<size_t>(state.selected)].key));
}

void handle_editor_command(SettingsState& state, int control_id, int code) {
    if (state.updating || state.selected < 0) {
        return;
    }
    if (control_id == kCheckboxId && code == BN_CLICKED) {
        bool checked = SendMessageW(state.checkbox, BM_GETCHECK, 0, 0) == BST_CHECKED;
        apply_value(state, checked ? "true" : "false");
    } else if (control_id == kChoiceId && code == CBN_SELCHANGE) {
        LRESULT position = SendMessageW(state.choice, CB_GETCURSEL, 0, 0);
        wchar_t name[128] = {};
        if (position != CB_ERR && SendMessageW(state.choice, CB_GETLBTEXTLEN, static_cast<WPARAM>(position), 0) < 128) {
            SendMessageW(state.choice, CB_GETLBTEXT, static_cast<WPARAM>(position), reinterpret_cast<LPARAM>(name));
            apply_value(state, utf8_from_utf16(name));
        }
    } else if (control_id == kEditId && code == EN_KILLFOCUS) {
        std::string typed = read_control_text(state.edit);
        if (typed != setting_value_text(state.specs, state.selected, state.file_text)) {
            apply_value(state, typed);
        }
    } else if (control_id == kSwatchId && code == BN_CLICKED) {
        pick_color(state);
    } else if (control_id == kResetId && code == BN_CLICKED) {
        reset_selected(state);
    }
}

bool handle_edit_key(SettingsState& state, UINT virtual_key) {
    if (virtual_key == VK_RETURN) {
        apply_value(state, read_control_text(state.edit));
        return true;
    }
    if (virtual_key == VK_ESCAPE) {
        show_editor(state);
        return true;
    }
    return false;
}

void draw_swatch(const SettingsState& state, const DRAWITEMSTRUCT& item) {
    Rgb color = {0, 0, 0};
    bool known = parse_hex_color(read_control_text(state.edit), color);
    HBRUSH fill = known ? CreateSolidBrush(RGB(color.red, color.green, color.blue)) : nullptr;
    FillRect(item.hDC, &item.rcItem, known ? fill : GetSysColorBrush(COLOR_BTNFACE));
    FrameRect(item.hDC, &item.rcItem, GetSysColorBrush(COLOR_WINDOWFRAME));
    if (fill != nullptr) {
        DeleteObject(fill);
    }
}

void set_message(SettingsState& state, const std::string& text, bool is_error) {
    state.message_is_error = is_error;
    set_text(state.message, text);
    InvalidateRect(state.message, nullptr, TRUE);
}

std::string read_control_text(HWND control) {
    int length = GetWindowTextLengthW(control);
    std::wstring text(static_cast<size_t>(length) + 1, L'\0');
    int copied = GetWindowTextW(control, text.data(), length + 1);
    text.resize(static_cast<size_t>(copied));
    return utf8_from_utf16(text);
}

void reload_file(SettingsState& state) {
    bool readable = false;
    std::string text = read_config_text(state.config_path, readable);
    state.editable = readable;
    if (readable) {
        state.file_text = text;
    }
    refresh_list_rows(state);
    refresh_theme_gallery(state);
    if (GetFocus() != state.edit) {
        show_editor(state);
    }
}

}  // namespace witty
