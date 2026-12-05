// MODULE: paths/app_data_folder
// RESPONSIBILITY: Name files in the Witty folder of the user's application data.
// DEPENDS ON: standard library
// EXPOSES: app_data_file_path, app_state_file_path
#pragma once

#include <filesystem>

namespace witty {

// Full path of `file_name` in the Witty folder of the user's application data ("%APPDATA%\Witty" on Windows).
// Empty when that folder is unknown. Creates nothing.
std::filesystem::path app_data_file_path(const std::filesystem::path& file_name);

// Full path of `file_name` in the folder for state that is not configuration (the saved session).
// Windows: the same folder as app_data_file_path. Linux: $XDG_STATE_HOME/witty, else ~/.local/state/witty.
std::filesystem::path app_state_file_path(const std::filesystem::path& file_name);

}  // namespace witty
