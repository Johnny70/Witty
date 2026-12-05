// MODULE: app/start_directory_posix
// RESPONSIBILITY: Linux implementation of checked_start_directory: absolute folder, no ".." part, must exist.
// DEPENDS ON: app/start_directory.h, text/text_encoding.h, log/log.h
// EXPOSES: see start_directory.h
#include "app/start_directory.h"

#include <filesystem>
#include <system_error>

#include "log/log.h"
#include "text/text_encoding.h"

namespace witty {

namespace {

bool has_control_character(const std::string& text) {
    for (char character : text) {
        if (static_cast<unsigned char>(character) < 0x20 || character == 0x7f) {
            return true;
        }
    }
    return false;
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

std::wstring checked_start_directory(const std::string& path_utf8) {
    if (path_utf8.empty()) {
        return L"";
    }
    std::filesystem::path path(path_utf8);
    if (!path.is_absolute() || has_control_character(path_utf8) || has_parent_part(path)) {
        log_error("start_directory", "folder refused: " + path_utf8.substr(0, 200));
        return L"";
    }
    std::error_code code;
    if (!std::filesystem::is_directory(path, code)) {
        log_error("start_directory", "folder does not exist: " + path_utf8.substr(0, 200));
        return L"";
    }
    return utf16_from_utf8(path_utf8);
}

}  // namespace witty
