// MODULE: settings_ui/settings_list
// RESPONSIBILITY: The search box, the category list and the list of settings with their value and state.
// DEPENDS ON: settings_ui/settings_state.h, config/settings_view.h
// EXPOSES: create_list_controls, show_category, show_search_results, refresh_list_rows
#pragma once

#include "settings_ui/settings_state.h"

namespace witty {

// Creates the search box, category list and settings list as children of state.window.
void create_list_controls(SettingsState& state);

// Lists the settings of the category at `position` in setting_categories() and selects the first.
void show_category(SettingsState& state, int position);

// Lists the settings matching the text of the search box (all categories) and selects the first.
// An empty box shows the category that is selected in the category list.
void show_search_results(SettingsState& state);

// Rebuilds the rows (value and state columns) for state.shown and keeps state.selected selected.
void refresh_list_rows(SettingsState& state);

// Makes the setting in `row` of the list the selected one.
void select_row(SettingsState& state, int row);

}  // namespace witty
