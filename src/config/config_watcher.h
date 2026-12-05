// MODULE: config/config_watcher
// RESPONSIBILITY: Notice that witty.conf was saved, by comparing its last-write time and size (std::filesystem).
// DEPENDS ON: standard library
// EXPOSES: ConfigWatcher
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace witty {

class ConfigWatcher {
public:
    // Watches `path`. The state of the file at this moment counts as already seen.
    explicit ConfigWatcher(std::filesystem::path path);

    // True once after each change (created, saved, deleted). Looks at the file system on every call.
    bool changed();

private:
    // Last-write time and size of the file; 0 and 0 when it does not exist.
    struct Stamp {
        std::uint64_t written = 0;
        std::uint64_t size = 0;
        bool operator==(const Stamp&) const = default;
    };
    Stamp read_stamp() const;

    std::filesystem::path path_;
    Stamp seen_;
};

}  // namespace witty
