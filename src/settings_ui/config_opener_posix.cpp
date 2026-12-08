// MODULE: settings_ui/config_opener_posix
// RESPONSIBILITY: Implementation of open_config_in_editor with xdg-open.
// DEPENDS ON: settings_ui/config_opener.h, log/log.h
// EXPOSES: see config_opener.h
#include "settings_ui/config_opener.h"

#include <spawn.h>

#include <cstring>
#include <fstream>
#include <string>
#include <system_error>

#include "log/log.h"

extern char** environ;

namespace witty {

namespace {

constexpr const char* kNewFileHeader = "# Witty settings. One 'key = value' per line; changes apply while Witty runs.\n";

bool create_if_missing(const std::filesystem::path& config_path) {
    std::error_code error;
    if (std::filesystem::exists(config_path, error)) {
        return true;
    }
    std::filesystem::create_directories(config_path.parent_path(), error);
    if (error) {
        log_error("config_opener", "cannot create the settings folder: " + error.message());
        return false;
    }
    std::ofstream file(config_path);
    file << kNewFileHeader;
    file.close();
    if (!file.good()) {
        log_error("config_opener", "cannot create " + config_path.string());
        return false;
    }
    return true;
}

int start_xdg_open(const std::filesystem::path& target_path) {
    std::string program = "xdg-open";
    std::string target = target_path.string();
    char* arguments[] = {program.data(), target.data(), nullptr};
    pid_t child = 0;
    int result = posix_spawnp(&child, "xdg-open", nullptr, nullptr, arguments, environ);
    if (result != 0) {
        log_error("config_opener", "xdg-open failed: " + std::string(std::strerror(result)));
        return 1;
    }
    return 0;
}

}  // namespace

int open_folder(const std::filesystem::path& folder) {
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    if (folder.empty() || error) {
        log_error("config_opener", "cannot create " + folder.string());
        return 1;
    }
    return start_xdg_open(folder);
}

int open_config_in_editor(const std::filesystem::path& config_path) {
    if (config_path.empty()) {
        log_error("config_opener", "no application data folder, settings cannot be opened");
        return 1;
    }
    if (!create_if_missing(config_path)) {
        return 1;
    }
    return start_xdg_open(config_path);
}

}  // namespace witty
