// MODULE: app/graphics_path_policy
// RESPONSIBILITY: Implementation of the graphics file path whitelist.
// DEPENDS ON: app/graphics_path_policy.h
// EXPOSES: see graphics_path_policy.h
#include "app/graphics_path_policy.h"

#include <cwctype>
#include <sstream>

namespace witty {

namespace {

// Backslashes, lower case, no trailing separator.
std::wstring normalized(const std::wstring& path) {
    std::wstring result;
    for (wchar_t character : path) {
        result.push_back(character == L'/' ? L'\\' : static_cast<wchar_t>(std::towlower(character)));
    }
    while (result.size() > 3 && result.back() == L'\\') {
        result.pop_back();
    }
    return result;
}

bool has_drive_prefix(const std::wstring& path) {
    return path.size() >= 3 && std::iswalpha(path[0]) != 0 && path[1] == L':' && path[2] == L'\\';
}

bool parts_are_safe(const std::wstring& path) {
    if (path.find_first_of(L"?*<>|\"") != std::wstring::npos || path.find(L':', 2) != std::wstring::npos) {
        return false;
    }
    std::wistringstream parts(path.substr(3));
    std::wstring part;
    while (std::getline(parts, part, L'\\')) {
        if (part == L"..") {
            return false;
        }
    }
    return true;
}

bool is_inside(const std::wstring& path, const std::wstring& root) {
    if (path.size() <= root.size() || path.compare(0, root.size(), root) != 0) {
        return false;
    }
    return root.back() == L'\\' || path[root.size()] == L'\\';
}

}  // namespace

bool drive_path_is_plain(const std::wstring& path) {
    std::wstring clean = normalized(path);
    return has_drive_prefix(clean) && parts_are_safe(clean);
}

bool graphics_path_allowed(const std::wstring& path, const std::vector<std::wstring>& roots) {
    std::wstring clean = normalized(path);
    if (!has_drive_prefix(clean) || !parts_are_safe(clean)) {
        return false;
    }
    for (const std::wstring& root : roots) {
        std::wstring clean_root = normalized(root);
        if (has_drive_prefix(clean_root) && is_inside(clean, clean_root)) {
            return true;
        }
    }
    return false;
}

bool graphics_temp_file_name_ok(const std::wstring& path) {
    size_t separator = path.find_last_of(L"\\/");
    std::wstring name = separator == std::wstring::npos ? path : path.substr(separator + 1);
    return name.find(L"tty-graphics-protocol") != std::wstring::npos;
}

}  // namespace witty
