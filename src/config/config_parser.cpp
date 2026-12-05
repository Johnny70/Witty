// MODULE: config/config_parser
// RESPONSIBILITY: Implementation of parse_config.
// DEPENDS ON: config/config_parser.h, config/config_line.h, config/setting_schema.h,
//             config/setting_validation.h, config/theme_settings.h, config/theme_catalog.h
// EXPOSES: see config_parser.h
#include "config/config_parser.h"

#include <sstream>

#include "config/config_line.h"
#include "config/setting_schema.h"
#include "config/setting_validation.h"
#include "config/theme_catalog.h"
#include "config/theme_settings.h"

namespace witty {

namespace {

// Puts an already validated value into `config`. `key` must come from the setting table.
void store_setting(const std::string& key, const std::string& value, const std::vector<CatalogTheme>& catalog,
                   Config& config) {
    if (key == "font_family") {
        config.font_family = value;
    } else if (key == "font_size") {
        config.font_size = std::stof(value);
    } else if (key == "scrollback_lines") {
        config.scrollback_lines = std::stoi(value);
    } else if (key == "window_width") {
        config.window_width = std::stoi(value);
    } else if (key == "window_height") {
        config.window_height = std::stoi(value);
    } else if (key == "check_for_updates") {
        config.check_for_updates = value == "true";
    } else if (key == "update_url") {
        config.update_url = value;
    } else if (key == "padding") {
        config.padding = std::stoi(value);
    } else if (key == "screensaver_minutes") {
        config.screensaver_minutes = std::stoi(value);
    } else if (key == "restore_session") {
        config.restore_session = value == "true";
    } else if (key == "startup_screen") {
        config.startup_screen = value == "always"  ? StartupScreen::Always
                                : value == "never" ? StartupScreen::Never
                                                   : StartupScreen::FirstTime;
    } else if (key == "cursor_blink") {
        config.cursor_blink = value == "true";
    } else if (key == "alt_sends_escape") {
        config.alt_sends_escape = value == "true";
    } else if (key == "confirm_multiline_paste") {
        config.confirm_multiline_paste = value == "true";
    } else if (key == "cursor_shape") {
        config.cursor_shape = value == "block"       ? CursorShape::Block
                              : value == "underline" ? CursorShape::Underline
                                                     : CursorShape::Bar;
    } else if (key == "theme") {
        config.theme = find_catalog_theme(catalog, value).value();
    } else {
        apply_theme_setting(key, value, config.theme);
    }
}

std::string theme_names_text(const std::vector<CatalogTheme>& catalog) {
    std::string names;
    for (const CatalogTheme& entry : catalog) {
        names += (names.empty() ? "" : ", ") + entry.name;
    }
    return names;
}

// Returns "" when the line was applied, otherwise the reason it was rejected.
std::string apply_setting(const std::vector<SettingSpec>& settings, const std::vector<CatalogTheme>& catalog,
                          const std::string& key, const std::string& value, Config& config) {
    if (value.empty()) {
        return "missing value for " + key;
    }
    if (key == "map") {
        KeyBinding binding;
        std::string reason = parse_key_binding(value, binding);
        if (reason.empty()) {
            config.key_bindings.push_back(binding);
        }
        return reason;
    }
    int index = find_setting(settings, key);
    if (index < 0) {
        return "unknown key: " + key;
    }
    std::string reason = validate_setting_value(settings[static_cast<size_t>(index)], value);
    if (reason.empty() && key == "theme" && !find_catalog_theme(catalog, value).has_value()) {
        reason = "unknown theme: " + value + " (known: " + theme_names_text(catalog) + ")";
    }
    if (reason.empty()) {
        store_setting(key, value, catalog, config);
    }
    return reason;
}

}  // namespace

ParsedConfig parse_config(const std::string& text, const std::vector<CustomTheme>& custom_themes) {
    ParsedConfig parsed;
    std::vector<CatalogTheme> catalog = build_theme_catalog(custom_themes);
    std::vector<SettingSpec> settings = all_settings();
    std::istringstream stream(text);
    std::string raw_line;
    int line_number = 0;
    while (std::getline(stream, raw_line)) {
        ++line_number;
        ConfigLine line = split_config_line(raw_line);
        if (!line.is_setting) {
            continue;
        }
        std::string reason = apply_setting(settings, catalog, line.key, line.value, parsed.config);
        if (!reason.empty()) {
            parsed.issues.push_back({line_number, reason});
        }
    }
    return parsed;
}

}  // namespace witty
