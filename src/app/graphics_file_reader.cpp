// MODULE: app/graphics_file_reader
// RESPONSIBILITY: Implementation of read_graphics_file.
// DEPENDS ON: app/graphics_file_reader.h, app/graphics_path_policy.h, text/text_encoding.h, log/log.h
// EXPOSES: see graphics_file_reader.h
#include "app/graphics_file_reader.h"

#include <windows.h>

#include <vector>

#include "app/graphics_path_policy.h"
#include "log/log.h"
#include "paths/user_folders.h"
#include "text/text_encoding.h"
#include "vt/graphics/graphics_state.h"

namespace witty {

namespace {

constexpr DWORD kPathBufferChars = 2048;

// GetFinalPathNameByHandle returns \\?\C:\... ; the policy wants C:\...
std::wstring final_path_of(HANDLE file) {
    wchar_t buffer[kPathBufferChars] = {};
    DWORD length = GetFinalPathNameByHandleW(file, buffer, kPathBufferChars, FILE_NAME_NORMALIZED);
    if (length == 0 || length >= kPathBufferChars) {
        return std::wstring();
    }
    std::wstring path(buffer, length);
    return path.compare(0, 4, L"\\\\?\\") == 0 ? path.substr(4) : path;
}

bool refuse(const std::string& path, const std::string& reason, std::string& error) {
    log_error("graphics", "file refused (" + reason + "): " + path.substr(0, 200));
    error = "EPERM:" + reason;
    return false;
}

}  // namespace

bool read_graphics_file(const std::string& path, bool delete_after, std::string& bytes, std::string& error) {
    std::wstring wide_path = utf16_from_utf8(path);
    std::vector<std::wstring> roots = {temp_directory().wstring()};
    if (!delete_after) {
        roots.push_back(home_directory().wstring());
    }
    if (wide_path.empty() || !graphics_path_allowed(wide_path, roots)) {
        return refuse(path, "path not allowed", error);
    }
    if (delete_after && !graphics_temp_file_name_ok(wide_path)) {
        return refuse(path, "temporary file name not allowed", error);
    }
    HANDLE file = CreateFileW(wide_path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return refuse(path, "cannot open file", error);
    }
    LARGE_INTEGER size = {};
    bool allowed = GetFileType(file) == FILE_TYPE_DISK && GetFileSizeEx(file, &size) != 0 && size.QuadPart > 0 &&
                   static_cast<unsigned long long>(size.QuadPart) <= kMaxImageBytes &&
                   graphics_path_allowed(final_path_of(file), roots);
    if (!allowed) {
        CloseHandle(file);
        return refuse(path, "not a regular file inside the allowed folders or too large", error);
    }
    bytes.resize(static_cast<size_t>(size.QuadPart));
    DWORD read = 0;
    bool read_ok = ReadFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &read, nullptr) != 0 &&
                   read == bytes.size();
    CloseHandle(file);
    if (!read_ok) {
        bytes.clear();
        return refuse(path, "read failed", error);
    }
    if (delete_after && DeleteFileW(wide_path.c_str()) == 0) {
        log_error("graphics", "could not delete temporary file: " + path.substr(0, 200));
    }
    return true;
}

}  // namespace witty
