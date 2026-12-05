// MODULE: app/new_window_posix
// RESPONSIBILITY: Implementation of launch_new_window for Linux: start this program again with posix_spawn.
// DEPENDS ON: app/new_window.h, paths/user_folders.h, log/log.h
// EXPOSES: see new_window.h
#include "app/new_window.h"

#include <spawn.h>

#include <cstring>
#include <string>

#include "log/log.h"
#include "paths/user_folders.h"

extern char** environ;

namespace witty {

namespace {

// `extra_argument` may be null. The child is not waited for; it is reaped by init when it ends.
bool launch_self(const char* extra_argument) {
    std::string path = own_executable_path().string();
    if (path.empty()) {
        return false;
    }
    std::string program = path;
    std::string extra = extra_argument == nullptr ? "" : extra_argument;
    char* arguments[] = {program.data(), extra.empty() ? nullptr : extra.data(), nullptr};
    pid_t child = 0;
    int result = posix_spawn(&child, path.c_str(), nullptr, nullptr, arguments, environ);
    if (result != 0) {
        log_error("new_window", "posix_spawn failed: " + std::string(std::strerror(result)));
        return false;
    }
    return true;
}

}  // namespace

bool launch_new_window() { return launch_self(nullptr); }

bool launch_settings_window() { return launch_self("--settings"); }

}  // namespace witty
