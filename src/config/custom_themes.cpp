// MODULE: config/custom_themes
// RESPONSIBILITY: Implementation of the custom theme files.
// DEPENDS ON: config/custom_themes.h, text/text_encoding.h
// EXPOSES: see custom_themes.h
#include "config/custom_themes.h"

#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <system_error>

#include "config/config_line.h"
#include "config/setting_schema.h"
#include "config/setting_validation.h"
#include "config/theme_settings.h"
#include "log/log.h"
#include "text/text_encoding.h"
#include "theme/builtin_themes.h"

namespace witty {

namespace {

constexpr wchar_t kThemeFileExtension[] = L".conf";

bool is_valid_theme_name(const std::string& name) {
    std::vector<SettingSpec> settings = all_settings();
    const SettingSpec& theme_spec = settings[static_cast<size_t>(find_setting(settings, "theme"))];
    return validate_setting_value(theme_spec, name).empty() && trim_text(name) == name;
}

bool has_theme_extension(const std::filesystem::path& path) {
    std::wstring extension = path.extension().wstring();
    std::transform(extension.begin(), extension.end(), extension.begin(), [](wchar_t character) {
        return static_cast<wchar_t>(std::towlower(character));
    });
    return extension == kThemeFileExtension;
}

// Returns "" when the line was applied, otherwise why it was rejected.
std::string apply_theme_file_line(const ConfigLine& line, bool& colors_seen, Theme& theme) {
    if (line.value.empty()) {
        return "missing value for " + line.key;
    }
    if (line.key == "theme") {
        std::optional<Theme> base = builtin_theme(line.value);
        if (!base.has_value()) {
            return "theme must name a built-in theme: " + line.value;
        }
        if (colors_seen) {
            return "the theme line must come before the color lines";
        }
        theme = base.value();
        return "";
    }
    if (!is_theme_setting_key(line.key)) {
        return "not a color or look key: " + line.key;
    }
    colors_seen = true;
    return apply_theme_setting(line.key, line.value, theme);
}

bool read_theme_file(const std::filesystem::path& path, std::string& text) {
    std::error_code error;
    std::uintmax_t size = std::filesystem::file_size(path, error);
    if (error || size > kMaxCustomThemeBytes) {
        log_error("custom_themes", path.string() + " is unreadable or larger than 8 KiB, skipped");
        return false;
    }
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        log_error("custom_themes", path.string() + " could not be opened, skipped");
        return false;
    }
    text.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return true;
}

}  // namespace

std::filesystem::path themes_folder_for(const std::filesystem::path& config_path) {
    if (config_path.empty()) {
        return std::filesystem::path();
    }
    return config_path.parent_path() / L"themes";
}

CustomThemeParse parse_custom_theme(const std::string& text) {
    CustomThemeParse parsed;
    std::istringstream stream(text);
    std::string raw_line;
    int line_number = 0;
    bool colors_seen = false;
    while (std::getline(stream, raw_line)) {
        ++line_number;
        ConfigLine line = split_config_line(raw_line);
        if (!line.is_setting) {
            continue;
        }
        std::string reason = apply_theme_file_line(line, colors_seen, parsed.theme);
        if (!reason.empty()) {
            parsed.problems.push_back("line " + std::to_string(line_number) + ": " + reason);
        }
    }
    return parsed;
}

std::vector<CustomTheme> load_custom_themes(const std::filesystem::path& folder) {
    std::vector<CustomTheme> themes;
    std::error_code error;
    if (folder.empty() || !std::filesystem::is_directory(folder, error)) {
        return themes;
    }
    std::vector<std::filesystem::path> files;
    for (std::filesystem::directory_iterator it(folder, error), end; !error && it != end; it.increment(error)) {
        if (it->is_regular_file(error) && has_theme_extension(it->path())) {
            files.push_back(it->path());
        }
    }
    if (error) {
        log_error("custom_themes", "themes folder could not be listed: " + error.message());
    }
    std::sort(files.begin(), files.end());
    for (const std::filesystem::path& path : files) {
        std::string name = utf8_from_utf16(path.stem().wstring());
        std::string text;
        if (themes.size() >= kMaxCustomThemes) {
            log_error("custom_themes", "more than 64 theme files, " + path.string() + " and the rest are skipped");
            break;
        }
        if (!is_valid_theme_name(name)) {
            log_error("custom_themes", path.string() + ": the name may only contain letters, digits, spaces and -, skipped");
        } else if (builtin_theme(name).has_value()) {
            log_error("custom_themes", path.string() + ": the name belongs to a built-in theme, skipped");
        } else if (read_theme_file(path, text)) {
            CustomThemeParse parsed = parse_custom_theme(text);
            for (const std::string& problem : parsed.problems) {
                log_error("custom_themes", path.string() + " " + problem);
            }
            themes.push_back({name, parsed.theme});
        }
    }
    return themes;
}

}  // namespace witty
