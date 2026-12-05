// MODULE: config/config_watcher
// RESPONSIBILITY: Implementation of ConfigWatcher.
// DEPENDS ON: config/config_watcher.h
// EXPOSES: see config_watcher.h
#include "config/config_watcher.h"

#include <system_error>
#include <utility>

namespace witty {

ConfigWatcher::ConfigWatcher(std::filesystem::path path) : path_(std::move(path)), seen_(read_stamp()) {}

ConfigWatcher::Stamp ConfigWatcher::read_stamp() const {
    Stamp stamp;
    std::error_code code;
    if (path_.empty()) {
        return stamp;
    }
    std::filesystem::file_time_type written = std::filesystem::last_write_time(path_, code);
    if (code) {
        return stamp;  // missing file
    }
    std::uintmax_t size = std::filesystem::file_size(path_, code);
    if (code) {
        return stamp;
    }
    stamp.written = static_cast<std::uint64_t>(written.time_since_epoch().count());
    stamp.size = static_cast<std::uint64_t>(size);
    return stamp;
}

bool ConfigWatcher::changed() {
    Stamp now = read_stamp();
    if (now == seen_) {
        return false;
    }
    seen_ = now;
    return true;
}

}  // namespace witty
