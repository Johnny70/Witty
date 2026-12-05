// MODULE: paths/user_folders_windows
// RESPONSIBILITY: Windows implementation of own_executable_path, temp_directory and home_directory.
// DEPENDS ON: paths/user_folders.h, log/log.h, Win32
// EXPOSES: see user_folders.h
#include "paths/user_folders.h"

#include <windows.h>

#include <string>

#include "log/log.h"

namespace witty {

namespace {

constexpr DWORD kPathBufferChars = 2048;

}  // namespace

std::filesystem::path own_executable_path() {
    wchar_t path[MAX_PATH];
    DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) {
        log_error("paths", "own executable path unavailable, win32 error " + std::to_string(GetLastError()));
        return std::filesystem::path();
    }
    return std::filesystem::path(std::wstring(path, length));
}

unsigned long own_process_id() { return GetCurrentProcessId(); }

std::filesystem::path temp_directory() {
    wchar_t buffer[kPathBufferChars] = {};
    DWORD length = GetTempPathW(kPathBufferChars, buffer);
    return length == 0 || length >= kPathBufferChars ? std::filesystem::path()
                                                     : std::filesystem::path(std::wstring(buffer, length));
}

std::filesystem::path home_directory() {
    wchar_t buffer[kPathBufferChars] = {};
    DWORD length = GetEnvironmentVariableW(L"USERPROFILE", buffer, kPathBufferChars);
    return length == 0 || length >= kPathBufferChars ? std::filesystem::path()
                                                     : std::filesystem::path(std::wstring(buffer, length));
}

}  // namespace witty
