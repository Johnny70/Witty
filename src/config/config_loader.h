// MODULE: config/config_loader
// RESPONSIBILITY: Find and read witty.conf from the one allowed location and log problems.
// DEPENDS ON: config/config_parser.h, config/custom_themes.h, log/log.h, paths/app_data_folder.h
// EXPOSES: kMaxConfigFileBytes, default_config_path, load_config_file, load_config
#pragma once

#include <cstddef>
#include <filesystem>
#include <string>

#include "config/config.h"

namespace witty {

constexpr size_t kMaxConfigFileBytes = 64 * 1024;

// "%APPDATA%\Witty\witty.conf". Empty when %APPDATA% is not set. This is the only location
// Witty reads configuration from; the current directory and PATH are never used.
std::filesystem::path default_config_path();

// `theme` may name a file of the themes folder next to the file (see custom_themes.h).
// Missing file: defaults, logged as info. Unreadable or oversized file: defaults, logged as
// error. Every rejected line is logged with its line number.
Config load_config_file(const std::filesystem::path& path);

// Loads the file at default_config_path(). When it does not exist, a commented starter file is
// created there first (the folder too).
Config load_config();

}  // namespace witty
