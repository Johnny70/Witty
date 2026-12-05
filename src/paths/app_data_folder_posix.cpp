// MODULE: paths/app_data_folder_posix
// RESPONSIBILITY: The Linux/POSIX application data folder: $XDG_CONFIG_HOME/witty, else ~/.config/witty; state in $XDG_STATE_HOME/witty.
// DEPENDS ON: paths/app_data_folder.h, standard library
// EXPOSES: see app_data_folder.h
#include "paths/app_data_folder.h"

#include <cstdlib>

namespace witty {

std::filesystem::path app_data_file_path(const std::filesystem::path& file_name) {
    if (file_name.empty()) {
        return std::filesystem::path();
    }
    const char* config_home = std::getenv("XDG_CONFIG_HOME");
    if (config_home != nullptr && config_home[0] == '/') {
        return std::filesystem::path(config_home) / "witty" / file_name;
    }
    const char* home = std::getenv("HOME");
    if (home == nullptr || home[0] != '/') {
        return std::filesystem::path();
    }
    return std::filesystem::path(home) / ".config" / "witty" / file_name;
}

std::filesystem::path app_state_file_path(const std::filesystem::path& file_name) {
    if (file_name.empty()) {
        return std::filesystem::path();
    }
    const char* state_home = std::getenv("XDG_STATE_HOME");
    if (state_home != nullptr && state_home[0] == '/') {
        return std::filesystem::path(state_home) / "witty" / file_name;
    }
    const char* home = std::getenv("HOME");
    if (home == nullptr || home[0] != '/') {
        return std::filesystem::path();
    }
    return std::filesystem::path(home) / ".local" / "state" / "witty" / file_name;
}

}  // namespace witty
