// MODULE: settings_ui/settings_editor
// RESPONSIBILITY: The panel under the list where the selected setting is changed, reset and saved to witty.conf.
// DEPENDS ON: settings_ui/settings_state.h, config/config_text_edit.h, config/config_saver.h, config/settings_view.h
// EXPOSES: create_editor_controls, show_editor, apply_value, reset_selected, handle_editor_command, handle_edit_key, draw_swatch, set_message, read_control_text, reload_file
#pragma once

#include <string>

#include "settings_ui/settings_state.h"

namespace witty {

// Creates the editor controls as children of state.window (value controls stay hidden until a setting is selected).
void create_editor_controls(SettingsState& state);

// Shows the control that fits the selected setting with its current value, or hides them all
// when nothing is selected. Replaces the message line with a note on when the setting takes effect.
void show_editor(SettingsState& state);

// Sets the selected setting to `text` and saves witty.conf. Empty text for a text or color
// setting resets it. Returns false (with a message under the editor) when the value is refused
// or the file cannot be written; the file is then unchanged.
bool apply_value(SettingsState& state, const std::string& text);

// Removes the selected setting from witty.conf so it falls back to its built-in value.
bool reset_selected(SettingsState& state);

// A WM_COMMAND from one of the editor controls (`control_id` is a ControlId, `code` the
// notification such as BN_CLICKED, CBN_SELCHANGE or EN_KILLFOCUS). Ignored while the program itself updates controls.
void handle_editor_command(SettingsState& state, int control_id, int code);

// Enter in the text box saves its text, Escape puts back the saved value. Returns true when the key was used.
bool handle_edit_key(SettingsState& state, UINT virtual_key);

// Paints the color swatch next to the color text box.
void draw_swatch(const SettingsState& state, const DRAWITEMSTRUCT& item);

// Shows `text` under the editor, in red when `is_error`.
void set_message(SettingsState& state, const std::string& text, bool is_error);

// The text of a window as UTF-8.
std::string read_control_text(HWND control);

// Reads witty.conf again (first load, or after someone else changed it) and refreshes list and editor.
void reload_file(SettingsState& state);

}  // namespace witty
