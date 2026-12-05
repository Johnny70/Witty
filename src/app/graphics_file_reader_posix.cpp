// MODULE: app/graphics_file_reader_posix
// RESPONSIBILITY: Linux implementation of read_graphics_file with the same whitelist as Windows:
//                 temp directory or home folder (t=t only temp), real path checked after links, regular file, size cap.
// DEPENDS ON: app/graphics_file_reader.h, paths/user_folders.h, vt/graphics/graphics_state.h, log/log.h
// EXPOSES: see graphics_file_reader.h
#include "app/graphics_file_reader.h"

#include <filesystem>
#include <fstream>
#include <system_error>
#include <vector>

#include "log/log.h"
#include "paths/user_folders.h"
#include "vt/graphics/graphics_state.h"

namespace witty {

namespace {

bool refuse(const std::string& path, const std::string& reason, std::string& error) {
    log_error("graphics", "file refused (" + reason + "): " + path.substr(0, 200));
    error = "EPERM:" + reason;
    return false;
}

// True when `real_path` (no links left) lies inside `root` (compared as whole path parts).
bool is_inside(const std::filesystem::path& real_path, const std::filesystem::path& root) {
    std::error_code code;
    std::filesystem::path real_root = std::filesystem::weakly_canonical(root, code);
    if (code || real_root.empty()) {
        return false;
    }
    std::filesystem::path relative = real_path.lexically_relative(real_root);
    return !relative.empty() && *relative.begin() != "..";
}

bool has_parent_part(const std::filesystem::path& path) {
    for (const std::filesystem::path& part : path) {
        if (part == "..") {
            return true;
        }
    }
    return false;
}

}  // namespace

bool read_graphics_file(const std::string& path, bool delete_after, std::string& bytes, std::string& error) {
    std::filesystem::path requested(path);
    if (path.empty() || !requested.is_absolute() || has_parent_part(requested)) {
        return refuse(path, "path not allowed", error);
    }
    if (delete_after && requested.filename().string().find("tty-graphics-protocol") == std::string::npos) {
        return refuse(path, "temporary file name not allowed", error);
    }
    std::error_code code;
    std::filesystem::path real_path = std::filesystem::canonical(requested, code);
    if (code) {
        return refuse(path, "cannot open file", error);
    }
    std::vector<std::filesystem::path> roots = {temp_directory()};
    if (!delete_after) {
        roots.push_back(home_directory());
    }
    bool inside = false;
    for (const std::filesystem::path& root : roots) {
        inside = inside || is_inside(real_path, root);
    }
    std::uintmax_t size = std::filesystem::is_regular_file(real_path, code) ? std::filesystem::file_size(real_path, code) : 0;
    if (!inside || code || size == 0 || size > kMaxImageBytes) {
        return refuse(path, "not a regular file inside the allowed folders or too large", error);
    }
    std::ifstream file(real_path, std::ios::binary);
    bytes.resize(static_cast<std::size_t>(size));
    file.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if (!file || static_cast<std::uintmax_t>(file.gcount()) != size) {
        bytes.clear();
        return refuse(path, "read failed", error);
    }
    if (delete_after && !std::filesystem::remove(real_path, code)) {
        log_error("graphics", "could not delete temporary file: " + path.substr(0, 200));
    }
    return true;
}

}  // namespace witty
