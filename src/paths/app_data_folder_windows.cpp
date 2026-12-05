// MODULE: paths/app_data_folder_windows
// RESPONSIBILITY: The Windows application data folder (%APPDATA%).
// DEPENDS ON: paths/app_data_folder.h, Win32
// EXPOSES: see app_data_folder.h
#include "paths/app_data_folder.h"

#include <windows.h>

namespace witty {

std::filesystem::path app_data_file_path(const std::filesystem::path& file_name) {
    wchar_t buffer[MAX_PATH] = {};
    DWORD length = GetEnvironmentVariableW(L"APPDATA", buffer, MAX_PATH);
    if (length == 0 || length >= MAX_PATH || file_name.empty()) {
        return std::filesystem::path();
    }
    return std::filesystem::path(buffer) / L"Witty" / file_name;
}

std::filesystem::path app_state_file_path(const std::filesystem::path& file_name) {
    return app_data_file_path(file_name);
}

}  // namespace witty
