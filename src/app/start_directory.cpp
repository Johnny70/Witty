// MODULE: app/start_directory
// RESPONSIBILITY: Implementation of checked_start_directory.
// DEPENDS ON: app/start_directory.h
// EXPOSES: see start_directory.h
#include "app/start_directory.h"

#include <windows.h>

#include "app/graphics_path_policy.h"
#include "log/log.h"
#include "text/text_encoding.h"

namespace witty {

std::wstring checked_start_directory(const std::string& path_utf8) {
    if (path_utf8.empty()) {
        return L"";
    }
    std::wstring path = utf16_from_utf8(path_utf8);
    if (path.empty() || !drive_path_is_plain(path)) {
        log_error("start_directory", "folder refused: " + path_utf8.substr(0, 200));
        return L"";
    }
    for (wchar_t& character : path) {
        character = character == L'/' ? L'\\' : character;
    }
    DWORD attributes = GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        log_error("start_directory", "folder does not exist: " + path_utf8.substr(0, 200));
        return L"";
    }
    return path;
}

}  // namespace witty
