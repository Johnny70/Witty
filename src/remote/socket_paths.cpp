// MODULE: remote/socket_paths
// RESPONSIBILITY: Implementation of the socket naming.
// DEPENDS ON: remote/socket_paths.h
// EXPOSES: see socket_paths.h
#include "remote/socket_paths.h"

#include <unistd.h>

#include <cstdlib>

namespace witty {

namespace {

const std::string kPrefix = "witty-";
const std::string kSuffix = ".sock";

}  // namespace

std::filesystem::path remote_socket_folder() {
    const char* runtime = std::getenv("XDG_RUNTIME_DIR");
    if (runtime != nullptr && runtime[0] == '/') {
        return std::filesystem::path(runtime) / "witty";
    }
    return std::filesystem::path("/tmp") / ("witty-" + std::to_string(getuid()));
}

std::filesystem::path remote_socket_path(unsigned long process_id) {
    return remote_socket_folder() / (kPrefix + std::to_string(process_id) + kSuffix);
}

std::optional<unsigned long> process_id_of_socket_file(const std::string& file_name) {
    bool shaped_right = file_name.size() > kPrefix.size() + kSuffix.size() &&
                        file_name.compare(0, kPrefix.size(), kPrefix) == 0 &&
                        file_name.compare(file_name.size() - kSuffix.size(), kSuffix.size(), kSuffix) == 0;
    if (!shaped_right) {
        return std::nullopt;
    }
    std::string digits = file_name.substr(kPrefix.size(), file_name.size() - kPrefix.size() - kSuffix.size());
    if (digits.size() > 18) {
        return std::nullopt;
    }
    for (char character : digits) {
        if (character < '0' || character > '9') {
            return std::nullopt;
        }
    }
    return std::stoul(digits);
}

}  // namespace witty
