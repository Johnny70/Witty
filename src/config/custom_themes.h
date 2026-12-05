// MODULE: config/custom_themes
// RESPONSIBILITY: Read the user's own themes: one .conf file per theme in the themes folder next to witty.conf.
// DEPENDS ON: config/setting_schema.h, config/theme_settings.h, config/config_line.h, theme/builtin_themes.h, log/log.h
// EXPOSES: kMaxCustomThemeBytes, kMaxCustomThemes, CustomTheme, CustomThemeParse, themes_folder_for, parse_custom_theme, load_custom_themes
#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

#include "theme/theme.h"

namespace witty {

constexpr size_t kMaxCustomThemeBytes = 8 * 1024;
constexpr size_t kMaxCustomThemes = 64;

struct CustomTheme {
    std::string name;  // the file name without ".conf"
    Theme theme;
};

struct CustomThemeParse {
    Theme theme;                       // campbell (or the `theme` base line) with the file's colors applied
    std::vector<std::string> problems; // one per rejected line, never silently dropped
};

// "<folder of witty.conf>\themes". Empty when `config_path` is empty.
std::filesystem::path themes_folder_for(const std::filesystem::path& config_path);

// The text of one theme file: the same color and look lines as witty.conf (screen_effect, effect_strength, border_percent, border_color, foreground, background, cursor_color,
// selection_background, selection_foreground, color0 ... color15, written #rrggbb) and optionally one
// first line `theme <built-in name>` to start from that theme. Everything else is a problem.
CustomThemeParse parse_custom_theme(const std::string& text);

// Reads every `<name>.conf` of `folder` (at most kMaxCustomThemes files of at most kMaxCustomThemeBytes,
// names as allowed for the `theme` setting, not the name of a built-in theme), sorted by name. A missing
// folder gives an empty list. Every skipped file and every rejected line is logged.
std::vector<CustomTheme> load_custom_themes(const std::filesystem::path& folder);

}  // namespace witty
