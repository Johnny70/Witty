// MODULE: config/theme_settings
// RESPONSIBILITY: Implementation of the theme keys of witty.conf.
// DEPENDS ON: config/theme_settings.h, config/config.h, theme/hex_color.h
// EXPOSES: see theme_settings.h
#include "config/theme_settings.h"

#include <charconv>
#include <system_error>

#include "config/config.h"
#include "theme/hex_color.h"

namespace witty {

namespace {

const std::string kAnsiKeyPrefix = "color";

// Returns the ANSI index named by "color0" ... "color15", or -1.
int ansi_index_of(const std::string& key) {
    if (key.compare(0, kAnsiKeyPrefix.size(), kAnsiKeyPrefix) != 0) {
        return -1;
    }
    std::string number = key.substr(kAnsiKeyPrefix.size());
    int index = 0;
    const char* end = number.data() + number.size();
    std::from_chars_result result = std::from_chars(number.data(), end, index);
    bool well_formed = !number.empty() && result.ec == std::errc() && result.ptr == end;
    // "color05" is not accepted: one spelling per color.
    bool has_leading_zero = number.size() > 1 && number[0] == '0';
    if (!well_formed || has_leading_zero || index < 0 || index > 15) {
        return -1;
    }
    return index;
}

bool is_look_key(const std::string& key) {
    return key == "screen_effect" || key == "effect_strength" || key == "border_percent";
}

// Reads a whole number between `minimum` and `maximum`; returns "" and sets `number`, or the reason.
std::string parse_number(const std::string& key, const std::string& value, int minimum, int maximum, int& number) {
    const char* end = value.data() + value.size();
    std::from_chars_result result = std::from_chars(value.data(), end, number);
    if (value.empty() || result.ec != std::errc() || result.ptr != end) {
        return key + " must be a whole number";
    }
    if (number < minimum || number > maximum) {
        return key + " must be between " + std::to_string(minimum) + " and " + std::to_string(maximum);
    }
    return "";
}

std::string apply_look_setting(const std::string& key, const std::string& value, Theme& theme) {
    if (key == "screen_effect") {
        std::vector<std::string> names = screen_effect_names();
        for (size_t index = 0; index < names.size(); ++index) {
            if (names[index] == value) {
                theme.effect = static_cast<ScreenEffect>(index);
                return "";
            }
        }
        return "screen_effect must be one of: none, crawl, retro, crt";
    }
    int number = 0;
    if (key == "effect_strength") {
        std::string reason = parse_number(key, value, kMinEffectStrength, kMaxEffectStrength, number);
        if (reason.empty()) {
            theme.effect_strength = number;
        }
        return reason;
    }
    std::string reason = parse_number(key, value, 0, kMaxBorderPercent, number);
    if (reason.empty()) {
        theme.border_share = static_cast<float>(number) / 100.0f;
    }
    return reason;
}

std::string look_value(const std::string& key, const Theme& theme) {
    if (key == "screen_effect") {
        return screen_effect_names()[static_cast<size_t>(theme.effect)];
    }
    if (key == "effect_strength") {
        return std::to_string(theme.effect_strength);
    }
    return std::to_string(static_cast<int>(theme.border_share * 100.0f + 0.5f));
}

}  // namespace

bool is_theme_setting_key(const std::string& key) {
    bool is_named_color = key == "foreground" || key == "background" || key == "cursor_color" ||
                          key == "selection_background" || key == "selection_foreground" || key == "border_color";
    return is_named_color || ansi_index_of(key) >= 0 || is_look_key(key);
}

std::vector<std::string> screen_effect_names() { return {"none", "crawl", "retro", "crt"}; }

std::string apply_theme_setting(const std::string& key, const std::string& value, Theme& theme) {
    if (is_look_key(key)) {
        return apply_look_setting(key, value, theme);
    }
    Rgb color = {0, 0, 0};
    if (!parse_hex_color(value, color)) {
        return "must be a color like #rrggbb";
    }
    if (key == "foreground") {
        theme.foreground = color;
    } else if (key == "background") {
        theme.background = color;
    } else if (key == "cursor_color") {
        theme.cursor = color;
    } else if (key == "selection_background") {
        theme.selection_background = color;
    } else if (key == "selection_foreground") {
        theme.selection_foreground = color;
    } else if (key == "border_color") {
        theme.border = color;
    } else {
        theme.ansi[static_cast<size_t>(ansi_index_of(key))] = color;
    }
    return "";
}

std::string read_theme_setting(const std::string& key, const Theme& theme) {
    if (is_look_key(key)) {
        return look_value(key, theme);
    }
    std::optional<Rgb> color;
    if (key == "foreground") {
        color = theme.foreground;
    } else if (key == "background") {
        color = theme.background;
    } else if (key == "cursor_color") {
        color = theme.cursor;
    } else if (key == "selection_background") {
        color = theme.selection_background;
    } else if (key == "selection_foreground") {
        color = theme.selection_foreground;
    } else if (key == "border_color") {
        if (theme.border_share > 0.0f) {
            color = theme.border;
        }
    } else {
        color = theme.ansi[static_cast<size_t>(ansi_index_of(key))];
    }
    return color.has_value() ? format_hex_color(color.value()) : "";
}

}  // namespace witty
