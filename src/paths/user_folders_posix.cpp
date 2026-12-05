// MODULE: paths/user_folders_posix
// RESPONSIBILITY: Own executable, process id, temp and home folder on Linux/POSIX.
// DEPENDS ON: paths/user_folders.h, log/log.h, POSIX unistd
// EXPOSES: see user_folders.h
#include "paths/user_folders.h"

#include <unistd.h>

#include <cstdlib>
#include <system_error>

#include "log/log.h"

namespace witty {

std::filesystem::path own_executable_path() {
    std::error_code error;
    std::filesystem::path path = std::filesystem::read_symlink("/proc/self/exe", error);
    if (error) {
        log_error("user_folders", "cannot read /proc/self/exe: " + error.message());
        return std::filesystem::path();
    }
    return path;
}

unsigned long own_process_id() { return static_cast<unsigned long>(getpid()); }

std::filesystem::path temp_directory() {
    std::error_code error;
    std::filesystem::path folder = std::filesystem::temp_directory_path(error);
    if (error) {
        log_error("user_folders", "cannot find the temp folder: " + error.message());
        return std::filesystem::path();
    }
    return folder / "";
}

std::filesystem::path home_directory() {
    const char* home = std::getenv("HOME");
    if (home == nullptr || home[0] != '/') {
        return std::filesystem::path();
    }
    return std::filesystem::path(home);
}

}  // namespace witty
