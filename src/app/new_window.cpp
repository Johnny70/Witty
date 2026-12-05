// MODULE: app/new_window
// RESPONSIBILITY: Implementation of launch_new_window.
// DEPENDS ON: app/new_window.h, log/log.h
// EXPOSES: see new_window.h
#include "app/new_window.h"

#include <windows.h>

#include <string>

#include "log/log.h"
#include "paths/user_folders.h"

namespace witty {

namespace {

// Starts this program again. `arguments` are appended after the quoted program path.
bool launch_self(const std::wstring& arguments) {
    std::wstring path = own_executable_path().wstring();
    if (path.empty()) {
        return false;
    }
    std::wstring command_line = L"\"" + path + L"\"" + arguments;
    STARTUPINFOW startup = {};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process = {};
    if (!CreateProcessW(path.c_str(), command_line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr,
                        &startup, &process)) {
        log_error("new_window", "CreateProcess failed, error " + std::to_string(GetLastError()));
        return false;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

}  // namespace

bool launch_new_window() { return launch_self(L""); }

bool launch_settings_window() { return launch_self(L" --settings"); }

}  // namespace witty
