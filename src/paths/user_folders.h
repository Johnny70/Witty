// MODULE: paths/user_folders
// RESPONSIBILITY: Name the folders of the running program and of the user: own executable, temp, home.
// DEPENDS ON: standard library
// EXPOSES: own_executable_path, own_process_id, temp_directory, home_directory
#pragma once

#include <filesystem>

namespace witty {

// Full path of the running executable. Empty (and logged) when it cannot be read.
std::filesystem::path own_executable_path();

// Id of the running process (names its remote control endpoint).
unsigned long own_process_id();

// The folder for temporary files, with a closing separator. Empty when unknown.
std::filesystem::path temp_directory();

// The home folder of the user, without a closing separator. Empty when unknown.
std::filesystem::path home_directory();

}  // namespace witty
