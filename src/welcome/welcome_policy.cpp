// MODULE: welcome/welcome_policy
// RESPONSIBILITY: Implementation of the welcome policy and marker file (portable, std::filesystem).
// DEPENDS ON: welcome/welcome_policy.h, paths/app_data_folder.h, log/log.h
// EXPOSES: see welcome_policy.h
#include "welcome/welcome_policy.h"

#include <fstream>
#include <system_error>

#include "log/log.h"
#include "paths/app_data_folder.h"

namespace witty {

bool should_show_welcome(StartupScreen mode, bool marker_exists) {
    switch (mode) {
        case StartupScreen::Always: return true;
        case StartupScreen::Never: return false;
        case StartupScreen::FirstTime: return !marker_exists;
    }
    return false;
}

std::filesystem::path welcome_marker_path() {
    return app_data_file_path(L"welcome-shown");
}

bool welcome_marker_exists(const std::filesystem::path& path) {
    if (path.empty()) {
        log_error("welcome_policy", "no application data folder, the welcome screen cannot remember that it was shown");
        return false;
    }
    std::error_code code;
    return std::filesystem::is_regular_file(path, code);
}

bool write_welcome_marker(const std::filesystem::path& path) {
    if (path.empty()) {
        log_error("welcome_policy", "no application data folder, the welcome marker was not written");
        return false;
    }
    std::error_code code;
    std::filesystem::create_directories(path.parent_path(), code);
    if (code) {
        log_error("welcome_policy", "cannot create the welcome marker folder: " + code.message());
        return false;
    }
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) {
        log_error("welcome_policy", "cannot create the welcome marker file");
        return false;
    }
    return true;
}

}  // namespace witty
