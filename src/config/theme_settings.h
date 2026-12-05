// MODULE: config/theme_settings
// RESPONSIBILITY: The keys that change a theme: the colors (foreground, background, cursor_color, selection_background, selection_foreground, color0 ... color15, border_color) and the look (screen_effect, effect_strength, border_percent).
// DEPENDS ON: theme/theme.h, theme/hex_color.h, config/config.h
// EXPOSES: is_theme_setting_key, screen_effect_names, apply_theme_setting, read_theme_setting
#pragma once

#include <string>
#include <vector>

#include "theme/theme.h"

namespace witty {

// True for every key apply_theme_setting understands (the keys a custom theme file may contain besides `theme`).
bool is_theme_setting_key(const std::string& key);

// The names of the screen effects as written in witty.conf, in the order of ScreenEffect.
std::vector<std::string> screen_effect_names();

// Applies `value` to the theme setting named by `key`: #rrggbb for the colors, a name for screen_effect,
// a whole number for effect_strength and border_percent. Returns "" when applied, otherwise the reason it was
// rejected (the theme is unchanged). `key` must satisfy is_theme_setting_key.
std::string apply_theme_setting(const std::string& key, const std::string& value, Theme& theme);

// The value named by `key` as written in witty.conf, or "" when it is an optional color (cursor_color,
// selection_*, border_color) and is unset. `key` must satisfy is_theme_setting_key.
std::string read_theme_setting(const std::string& key, const Theme& theme);

}  // namespace witty
