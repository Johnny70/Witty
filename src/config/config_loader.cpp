// MODULE: config/config_loader
// RESPONSIBILITY: Implementation of config loading.
// DEPENDS ON: config/config_loader.h
// EXPOSES: see config_loader.h
#include "config/config_loader.h"

#include <filesystem>
#include <fstream>
#include <iterator>

#include "config/config_parser.h"
#include "config/custom_themes.h"
#include "paths/app_data_folder.h"
#include "log/log.h"

namespace witty {

std::filesystem::path default_config_path() {
    return app_data_file_path(L"witty.conf");
}

Config load_config_file(const std::filesystem::path& path) {
    if (path.empty()) {
        log_error("config", "no application data folder, using default settings");
        return Config{};
    }
    std::error_code error;
    if (!std::filesystem::exists(path, error)) {
        log_info("config", "no witty.conf found, using default settings");
        return Config{};
    }
    std::uintmax_t size = std::filesystem::file_size(path, error);
    if (error || size > kMaxConfigFileBytes) {
        log_error("config", "witty.conf unreadable or larger than 64 KiB, using default settings");
        return Config{};
    }
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        log_error("config", "witty.conf could not be opened, using default settings");
        return Config{};
    }
    std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    ParsedConfig parsed = parse_config(text, load_custom_themes(themes_folder_for(path)));
    for (const ConfigIssue& issue : parsed.issues) {
        log_error("config", "witty.conf line " + std::to_string(issue.line) + ": " + issue.message);
    }
    return parsed.config;
}

namespace {

constexpr const char* kNewConfigText =
    "# Witty settings. One 'key = value' per line; changes apply while Witty runs.\n"
    "# Lines starting with # are ignored. Remove the # to use an example.\n"
    "#\n"
    "# theme dracula\n"
    "# font_family Cascadia Mono\n"
    "# font_size 12\n"
    "# scrollback_lines 10000\n"
    "# cursor_shape beam\n"
    "# screensaver_minutes 10\n";

// Writes a commented starter file when witty.conf does not exist yet. Never overwrites.
void create_default_config_if_missing(const std::filesystem::path& path) {
    std::error_code error;
    if (path.empty() || std::filesystem::exists(path, error)) {
        return;
    }
    std::filesystem::create_directories(path.parent_path(), error);
    if (error) {
        log_error("config", "cannot create the settings folder: " + error.message());
        return;
    }
    std::ofstream file(path);
    file << kNewConfigText;
    file.close();
    if (!file.good()) {
        log_error("config", "cannot create witty.conf");
        return;
    }
    log_info("config", "created a starter witty.conf");
}

}  // namespace

Config load_config() {
    std::filesystem::path path = default_config_path();
    create_default_config_if_missing(path);
    return load_config_file(path);
}

}  // namespace witty
