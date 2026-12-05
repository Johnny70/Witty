// MODULE: config/settings_view
// RESPONSIBILITY: What the settings window shows: categories, search, and the value and state of each setting for a given file text.
// DEPENDS ON: config/setting_schema.h, config/custom_themes.h
// EXPOSES: setting_categories, category_title, settings_in_category, settings_matching, setting_value_text, setting_is_changed
#pragma once

#include <string>
#include <vector>

#include "config/custom_themes.h"
#include "config/setting_schema.h"

namespace witty {

// The categories in display order.
std::vector<SettingCategory> setting_categories();

// "Font", "Window", "Cursor", "Behavior", "Theme" or "Colors".
std::string category_title(SettingCategory category);

// Indexes into `settings` of the settings of one category, in table order.
std::vector<int> settings_in_category(const std::vector<SettingSpec>& settings, SettingCategory category);

// Indexes into `settings` whose key, label or description contains every word of `query`,
// ignoring case. An empty query matches all settings.
std::vector<int> settings_matching(const std::vector<SettingSpec>& settings, const std::string& query);

// The value Witty uses for `settings[index]` when it reads `file_text`: the last valid line for
// the key, otherwise the built-in value. Colors give #rrggbb (after the theme and every color
// line, with `custom_themes` as the themes a `theme` line may name); the optional colors give "" when unset. Text with a built-in value gives "".
std::string setting_value_text(const std::vector<SettingSpec>& settings, int index, const std::string& file_text,
                               const std::vector<CustomTheme>& custom_themes = {});

// True when some line of `file_text` sets `key`, valid or not.
bool setting_is_changed(const std::string& key, const std::string& file_text);

}  // namespace witty
