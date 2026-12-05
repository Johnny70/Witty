// MODULE: app/link_opener_posix
// RESPONSIBILITY: open_link for Linux: start xdg-open with the target.
// DEPENDS ON: app/link_opener.h, log/log.h
// EXPOSES: see link_opener.h (open_link)
#include <spawn.h>

#include <cstring>
#include <string>

#include "app/link_opener.h"
#include "log/log.h"

extern char** environ;

namespace witty {

bool open_link(const std::string& uri) {
    if (!is_openable_link(uri)) {
        log_error("link_opener", "refused to open link: " + uri.substr(0, 100));
        return false;
    }
    std::string program = "xdg-open";
    std::string target = uri;
    char* arguments[] = {program.data(), target.data(), nullptr};
    pid_t child = 0;
    int result = posix_spawnp(&child, "xdg-open", nullptr, nullptr, arguments, environ);
    if (result != 0) {
        log_error("link_opener", "xdg-open failed: " + std::string(std::strerror(result)));
        return false;
    }
    return true;
}

}  // namespace witty
