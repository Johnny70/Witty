// MODULE: app/last_folder_store
// RESPONSIBILITY: Remember the folder the user last stood in, in a small file, so the next window can start there.
// DEPENDS ON: app/session_store.h, session/session_file.h, paths/app_data_folder.h, log/log.h
// EXPOSES: default_last_folder_path, save_last_folder, load_last_folder
#pragma once

#include <filesystem>
#include <string>

namespace witty {

// "%APPDATA%\Witty\last_folder.txt". Empty when %APPDATA% is not set.
std::filesystem::path default_last_folder_path();

// Writes `folder` (UTF-8, '/' or '\') to `path`. Failures are logged and returned in `error`.
bool save_last_folder(const std::filesystem::path& path, const std::string& folder, std::string& error);

// The saved folder, or "" when there is no file, it is broken, or it holds no folder. Not checked for existence:
// checked_start_directory does that when a shell starts.
std::string load_last_folder(const std::filesystem::path& path);

}  // namespace witty
