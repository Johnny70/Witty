// MODULE: welcome/welcome_policy
// RESPONSIBILITY: Decide whether the welcome screen opens the first tab, and remember that it was shown.
// DEPENDS ON: config/config.h, log/log.h, paths/app_data_folder.h
// EXPOSES: should_show_welcome, welcome_marker_path, welcome_marker_exists, write_welcome_marker
#pragma once

#include <filesystem>
#include <string>

#include "config/config.h"

namespace witty {

// Always: true. Never: false. FirstTime: true until the marker file exists.
bool should_show_welcome(StartupScreen mode, bool marker_exists);

// "%APPDATA%\Witty\welcome-shown", the only place the marker is read from or written to.
// Empty when %APPDATA% is not set.
std::filesystem::path welcome_marker_path();

// True when the file exists. An empty path counts as "not shown" and is logged.
bool welcome_marker_exists(const std::filesystem::path& path);

// Creates the marker (and its folder). Failures are logged and returned as false.
bool write_welcome_marker(const std::filesystem::path& path);

}  // namespace witty
