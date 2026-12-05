// MODULE: config/settings_view
// RESPONSIBILITY: Implementation of the settings window's view of the settings.
// DEPENDS ON: config/settings_view.h
// EXPOSES: see settings_view.h
#include "config/settings_view.h"

#include <cctype>
#include <sstream>

#include "config/config_line.h"
#include "config/config_parser.h"
#include "config/setting_validation.h"
#include "config/theme_settings.h"

namespace witty {

namespace {

std::string lower_case(const std::string& text) {
    std::string result = text;
    for (char& character : result) {
        character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
    }
    return result;
}

bool contains_every_word(const std::string& haystack, const std::string& query) {
    std::istringstream words(lower_case(query));
    std::string word;
    while (words >> word) {
        if (haystack.find(word) == std::string::npos) {
            return false;
        }
    }
    return true;
}

}  // namespace

std::vector<SettingCategory> setting_categories() {
    return {SettingCategory::Font,     SettingCategory::Window, SettingCategory::Cursor,
            SettingCategory::Behavior, SettingCategory::Theme,  SettingCategory::Colors};
}

std::string category_title(SettingCategory category) {
    switch (category) {
        case SettingCategory::Font: return "Font";
        case SettingCategory::Window: return "Window";
        case SettingCategory::Cursor: return "Cursor";
        case SettingCategory::Behavior: return "Behavior";
        case SettingCategory::Theme: return "Theme";
        case SettingCategory::Colors: return "Colors";
    }
    return "";
}

std::vector<int> settings_in_category(const std::vector<SettingSpec>& settings, SettingCategory category) {
    std::vector<int> found;
    for (size_t index = 0; index < settings.size(); ++index) {
        if (settings[index].category == category) {
            found.push_back(static_cast<int>(index));
        }
    }
    return found;
}

std::vector<int> settings_matching(const std::vector<SettingSpec>& settings, const std::string& query) {
    std::vector<int> found;
    for (size_t index = 0; index < settings.size(); ++index) {
        const SettingSpec& spec = settings[index];
        std::string haystack = lower_case(spec.key + " " + spec.label + " " + spec.description);
        if (contains_every_word(haystack, query)) {
            found.push_back(static_cast<int>(index));
        }
    }
    return found;
}

std::string setting_value_text(const std::vector<SettingSpec>& settings, int index, const std::string& file_text,
                               const std::vector<CustomTheme>& custom_themes) {
    const SettingSpec& spec = settings[static_cast<size_t>(index)];
    // Colors and the look come from the parsed theme, so a built-in theme's own value is shown.
    if (spec.kind == SettingKind::Color || spec.key == "screen_effect" || spec.key == "effect_strength" ||
        spec.key == "border_percent") {
        return read_theme_setting(spec.key, parse_config(file_text, custom_themes).config.theme);
    }
    std::string value = spec.default_value;
    std::istringstream lines(file_text);
    std::string raw_line;
    while (std::getline(lines, raw_line)) {
        ConfigLine line = split_config_line(raw_line);
        if (line.is_setting && line.key == spec.key && validate_setting_value(spec, line.value).empty()) {
            value = line.value;
        }
    }
    return value;
}

bool setting_is_changed(const std::string& key, const std::string& file_text) {
    std::istringstream lines(file_text);
    std::string raw_line;
    while (std::getline(lines, raw_line)) {
        ConfigLine line = split_config_line(raw_line);
        if (line.is_setting && line.key == key) {
            return true;
        }
    }
    return false;
}

}  // namespace witty
