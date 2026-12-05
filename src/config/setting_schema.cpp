// MODULE: config/setting_schema
// RESPONSIBILITY: Implementation of the setting table.
// DEPENDS ON: config/setting_schema.h, config/config.h, config/theme_settings.h
// EXPOSES: see setting_schema.h
#include "config/setting_schema.h"

#include "config/config.h"
#include "config/theme_settings.h"

namespace witty {

namespace {

SettingSpec make_integer(const std::string& key, SettingCategory category, const std::string& label,
                         const std::string& description, int default_value, int minimum, int maximum,
                         bool applies_live) {
    SettingSpec spec;
    spec.key = key;
    spec.kind = SettingKind::Integer;
    spec.category = category;
    spec.label = label;
    spec.description = description;
    spec.default_value = std::to_string(default_value);
    spec.minimum = minimum;
    spec.maximum = maximum;
    spec.applies_live = applies_live;
    return spec;
}

SettingSpec make_boolean(const std::string& key, SettingCategory category, const std::string& label,
                         const std::string& description, bool default_value, bool applies_live) {
    SettingSpec spec;
    spec.key = key;
    spec.kind = SettingKind::Boolean;
    spec.category = category;
    spec.label = label;
    spec.description = description;
    spec.default_value = default_value ? "true" : "false";
    spec.applies_live = applies_live;
    return spec;
}

SettingSpec make_choice(const std::string& key, SettingCategory category, const std::string& label,
                        const std::string& description, const std::string& default_value,
                        const std::vector<std::string>& choices) {
    SettingSpec spec;
    spec.key = key;
    spec.kind = SettingKind::Choice;
    spec.category = category;
    spec.label = label;
    spec.description = description;
    spec.default_value = default_value;
    spec.choices = choices;
    spec.applies_live = true;
    return spec;
}

SettingSpec make_color(const std::string& key, const std::string& label, const std::string& description) {
    SettingSpec spec;
    spec.key = key;
    spec.kind = SettingKind::Color;
    spec.category = SettingCategory::Colors;
    spec.label = label;
    spec.description = description;
    spec.applies_live = true;
    return spec;
}

void add_font_and_window_settings(std::vector<SettingSpec>& settings) {
    SettingSpec font_family;
    font_family.key = "font_family";
    font_family.kind = SettingKind::Text;
    font_family.category = SettingCategory::Font;
    font_family.label = "Font";
    font_family.description = "Name of an installed font. Empty uses Cascadia Mono, then Consolas.";
    settings.push_back(font_family);
    settings.push_back(make_integer("font_size", SettingCategory::Font, "Font size",
                                    "Size in pixels at 100 % display scaling.", 18, kMinFontSize, kMaxFontSize, false));
    settings.push_back(make_integer("window_width", SettingCategory::Window, "Start width",
                                    "Width of a new window in pixels.", 1000, kMinWindowSize, kMaxWindowSize, false));
    settings.push_back(make_integer("window_height", SettingCategory::Window, "Start height",
                                    "Height of a new window in pixels.", 640, kMinWindowSize, kMaxWindowSize, false));
    settings.push_back(make_integer("padding", SettingCategory::Window, "Padding",
                                    "Pixels between the window edge and the terminal panes.", 0, 0, kMaxPadding, true));
    SettingSpec startup_screen = make_choice("startup_screen", SettingCategory::Window, "Welcome screen",
                                             "When the first tab shows the welcome screen. Ctrl+Shift+F1 opens it any time.",
                                             "first_time", {"first_time", "always", "never"});
    startup_screen.applies_live = false;  // only read when Witty starts
    settings.push_back(startup_screen);
    settings.push_back(make_integer("screensaver_minutes", SettingCategory::Window, "Screensaver (minutes)",
                                    "Minutes without keys or mouse before the Matrix rain starts. 0 = never. Any key stops it.",
                                    0, 0, kMaxScreensaverMinutes, true));
    settings.push_back(make_boolean("restore_session", SettingCategory::Window, "Restore tabs at start",
                                    "Reopen the tabs and splits that were open when the window was closed.", false, false));
}

void add_behavior_and_cursor_settings(std::vector<SettingSpec>& settings) {
    settings.push_back(make_choice("cursor_shape", SettingCategory::Cursor, "Cursor shape",
                                   "The cursor until a program asks for another.", "block",
                                   {"block", "underline", "beam"}));
    settings.push_back(make_boolean("cursor_blink", SettingCategory::Cursor, "Blinking cursor",
                                    "Make the cursor blink.", false, true));
    settings.push_back(make_integer("scrollback_lines", SettingCategory::Behavior, "Scrollback lines",
                                    "How many lines you can scroll back.", 10000, kMinScrollbackLines,
                                    kMaxScrollbackLines, false));
    settings.push_back(make_boolean("alt_sends_escape", SettingCategory::Behavior, "Alt sends Escape",
                                    "Alt plus a character sends Escape and the character (Meta).", true, true));
    settings.push_back(make_boolean("check_for_updates", SettingCategory::Behavior, "Check for updates",
                                    "Look for a newer Witty at start. Witty always asks before installing.", true, false));
    SettingSpec update_url;
    update_url.key = "update_url";
    update_url.kind = SettingKind::Text;
    update_url.category = SettingCategory::Behavior;
    update_url.label = "Update address";
    update_url.default_value = kDefaultUpdateUrl;
    update_url.description = "https:// address of version.json. Only change this if you host your own builds.";
    settings.push_back(update_url);
    settings.push_back(make_boolean("confirm_multiline_paste", SettingCategory::Behavior, "Confirm multi-line paste",
                                    "Ask before pasting several lines into a program that has not asked for bracketed paste.",
                                    true, true));
}

void add_color_settings(std::vector<SettingSpec>& settings) {
    SettingSpec theme;
    theme.key = "theme";
    theme.kind = SettingKind::Text;
    theme.category = SettingCategory::Theme;
    theme.label = "Theme";
    theme.default_value = "campbell";
    theme.description = "Name of a built-in theme or of a .conf file in the themes folder. Picking one resets the single colors below.";
    theme.applies_live = true;
    settings.push_back(theme);
    SettingSpec screen_effect = make_choice("screen_effect", SettingCategory::Theme, "Screen effect",
                                            "How the whole window is drawn: tilted (crawl), old glowing screen (retro), or calm monitor (crt).",
                                            "none", screen_effect_names());
    settings.push_back(screen_effect);
    settings.push_back(make_integer("effect_strength", SettingCategory::Theme, "Effect strength",
                                    "Percent. Tilt of crawl, scanlines and and dark corners of retro and crt.",
                                    100, kMinEffectStrength, kMaxEffectStrength, true));
    settings.push_back(make_integer("border_percent", SettingCategory::Theme, "Border width",
                                    "Frame around the terminal in percent of the window's shorter side. 0 = none.", 0, 0,
                                    kMaxBorderPercent, true));
    SettingSpec border_color = make_color("border_color", "Border", "Color of the frame (black unless set).");
    border_color.category = SettingCategory::Theme;
    settings.push_back(border_color);
    settings.push_back(make_color("foreground", "Text", "Default text color."));
    settings.push_back(make_color("background", "Background", "Default background color."));
    settings.push_back(make_color("cursor_color", "Cursor", "Cursor color. Unset swaps the cell colors."));
    settings.push_back(make_color("selection_background", "Selection background", "Unset swaps the cell colors."));
    settings.push_back(make_color("selection_foreground", "Selection text", "Unset swaps the cell colors."));
    for (int index = 0; index < 16; ++index) {
        settings.push_back(make_color("color" + std::to_string(index), "ANSI color " + std::to_string(index),
                                      "One of the 16 colors programs can ask for."));
    }
}

}  // namespace

std::vector<SettingSpec> all_settings() {
    std::vector<SettingSpec> settings;
    add_font_and_window_settings(settings);
    add_behavior_and_cursor_settings(settings);
    add_color_settings(settings);
    return settings;
}

int find_setting(const std::vector<SettingSpec>& settings, const std::string& key) {
    for (size_t index = 0; index < settings.size(); ++index) {
        if (settings[index].key == key) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

}  // namespace witty
