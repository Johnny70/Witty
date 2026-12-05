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

Config load_config() { return load_config_file(default_config_path()); }

}  // namespace witty
