// MODULE: app/welcome_command
// RESPONSIBILITY: Implementation of the welcome command line.
// DEPENDS ON: app/welcome_command.h, pty/shell_locator.h, log/log.h
// EXPOSES: see welcome_command.h
#include "app/welcome_command.h"

#include <windows.h>

#include "log/log.h"
#include "paths/user_folders.h"
#include "pty/shell_locator.h"

namespace witty {

namespace {

constexpr wchar_t kForbiddenInPath[] = L"\"&^%!|<>";

bool is_plain_drive_path(const std::wstring& path) {
    bool drive_start = path.size() > 3 && iswalpha(path[0]) && path[1] == L':' && path[2] == L'\\';
    return drive_start && path.find_first_of(kForbiddenInPath) == std::wstring::npos;
}

std::wstring environment_value(const wchar_t* name) {
    DWORD length = GetEnvironmentVariableW(name, nullptr, 0);
    if (length == 0) {
        return L"";
    }
    std::wstring value(length, L'\0');
    value.resize(GetEnvironmentVariableW(name, value.data(), length));
    return value;
}


}  // namespace

bool build_welcome_command(const std::wstring& cmd_path, const std::wstring& witty_path,
                           const std::wstring& shell_command, std::wstring& command, std::string& error) {
    if (!is_plain_drive_path(cmd_path) || !is_plain_drive_path(witty_path)) {
        error = "the path of cmd.exe or witty.exe is not a plain drive path";
        return false;
    }
    if (shell_command.empty()) {
        error = "no shell command";
        return false;
    }
    command = L"\"" + cmd_path + L"\" /d /s /c \"start \"\" /wait \"" + witty_path + L"\" --welcome & " + shell_command + L"\"";
    return true;
}

std::wstring find_welcome_command(const std::wstring& shell_command) {
    std::wstring witty_path = own_executable_path().wstring();
    std::wstring system_root = environment_value(L"SystemRoot");
    if (witty_path.empty() || system_root.empty()) {
        return L"";
    }
    std::wstring cmd_path = system_root + L"\\System32\\cmd.exe";
    if (first_existing_file({cmd_path}).empty()) {
        log_error("welcome_command", "cmd.exe is missing, the welcome screen is disabled");
        return L"";
    }
    std::wstring command;
    std::string error;
    if (!build_welcome_command(cmd_path, witty_path, shell_command, command, error)) {
        log_error("welcome_command", error);
        return L"";
    }
    return command;
}

}  // namespace witty
