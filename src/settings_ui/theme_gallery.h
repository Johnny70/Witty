// MODULE: settings_ui/theme_gallery
// RESPONSIBILITY: The theme gallery of the settings window: one card per theme, picking a card saves it, a button opens the folder for own themes.
// DEPENDS ON: settings_ui/settings_state.h, settings_ui/settings_editor.h, config/custom_themes.h, config/theme_catalog.h
// EXPOSES: create_theme_gallery, show_theme_gallery, hide_theme_gallery, refresh_theme_gallery, handle_gallery_command, current_theme_name
#pragma once

#include <string>

#include "settings_ui/settings_state.h"

namespace witty {

// Creates the gallery, its hint and its folder button as children of state.window (hidden at first).
void create_theme_gallery(SettingsState& state);

// Shows the gallery in place of the settings list and the editor, with the card of the theme in use selected.
void show_theme_gallery(SettingsState& state);

// Brings the list and the editor back.
void hide_theme_gallery(SettingsState& state);

// Reads the themes folder and witty.conf again and redraws the cards. Does nothing while the gallery is hidden.
void refresh_theme_gallery(SettingsState& state);

// A WM_COMMAND of the gallery (LBN_SELCHANGE saves the picked theme) or its folder button (opens the folder).
void handle_gallery_command(SettingsState& state, int control_id, int code);

// The name in the last valid `theme` line of `file_text`, or the default theme's name.
std::string current_theme_name(const SettingsState& state, const std::string& file_text);

}  // namespace witty
