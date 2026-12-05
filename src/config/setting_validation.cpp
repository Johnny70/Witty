// MODULE: config/setting_validation
// RESPONSIBILITY: Implementation of validate_setting_value.
// DEPENDS ON: config/setting_validation.h, update/https_url.h
// EXPOSES: see setting_validation.h
#include "config/setting_validation.h"

#include <cctype>
#include <charconv>
#include <system_error>

#include "theme/hex_color.h"
#include "update/https_url.h"

namespace witty {

namespace {

constexpr size_t kMaxTextLength = 64;

std::string validate_integer(const SettingSpec& spec, const std::string& value) {
    int parsed = 0;
    const char* end = value.data() + value.size();
    std::from_chars_result result = std::from_chars(value.data(), end, parsed);
    if (value.empty() || result.ec != std::errc() || result.ptr != end) {
        return "not a whole number: " + value;
    }
    if (parsed < spec.minimum || parsed > spec.maximum) {
        return "must be between " + std::to_string(spec.minimum) + " and " + std::to_string(spec.maximum);
    }
    return "";
}

std::string validate_choice(const SettingSpec& spec, const std::string& value) {
    std::string names;
    for (const std::string& choice : spec.choices) {
        if (choice == value) {
            return "";
        }
        names += (names.empty() ? "" : ", ") + choice;
    }
    return spec.key + " must be one of: " + names;
}

std::string validate_update_url(const std::string& value) {
    if (!parse_https_url(value).has_value()) {
        return "update_url must be a plain https:// address (max 200 characters)";
    }
    return "";
}

std::string validate_text(const SettingSpec& spec, const std::string& value) {
    if (spec.key == "update_url") {
        return validate_update_url(value);
    }
    std::string rule = spec.key + " may only contain letters, digits, spaces and - (max 64)";
    if (value.empty() || value.size() > kMaxTextLength) {
        return rule;
    }
    for (char character : value) {
        bool allowed = std::isalnum(static_cast<unsigned char>(character)) != 0 ||
                       character == ' ' || character == '-';
        if (!allowed) {
            return rule;
        }
    }
    return "";
}

}  // namespace

std::string validate_setting_value(const SettingSpec& spec, const std::string& value) {
    switch (spec.kind) {
        case SettingKind::Integer:
            return validate_integer(spec, value);
        case SettingKind::Boolean:
            return value == "true" || value == "false" ? "" : spec.key + " must be true or false";
        case SettingKind::Choice:
            return validate_choice(spec, value);
        case SettingKind::Text:
            return validate_text(spec, value);
        case SettingKind::Color: {
            Rgb color = {0, 0, 0};
            return parse_hex_color(value, color) ? "" : "must be a color like #rrggbb";
        }
    }
    return spec.key + " has an unknown kind";
}

std::string trim_text(const std::string& text) {
    size_t first = 0;
    while (first < text.size() && std::isspace(static_cast<unsigned char>(text[first])) != 0) {
        ++first;
    }
    size_t last = text.size();
    while (last > first && std::isspace(static_cast<unsigned char>(text[last - 1])) != 0) {
        --last;
    }
    return text.substr(first, last - first);
}

}  // namespace witty
