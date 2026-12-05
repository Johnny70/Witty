// MODULE: pty/shell_locator
// RESPONSIBILITY: Implementation of whitelisted shell lookup.
// DEPENDS ON: pty/shell_locator.h, log/log.h
// EXPOSES: see shell_locator.h
#include "pty/shell_locator.h"

#include <windows.h>

#include "log/log.h"

namespace witty {

namespace {

std::wstring environment_value(const wchar_t* name) {
    DWORD length = GetEnvironmentVariableW(name, nullptr, 0);
    if (length == 0) {
        return L"";
    }
    std::wstring value(length, L'\0');
    DWORD copied = GetEnvironmentVariableW(name, value.data(), length);
    value.resize(copied);
    return value;
}

bool is_existing_file(const std::wstring& path) {
    DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

}  // namespace

std::wstring first_existing_file(const std::vector<std::wstring>& candidates) {
    for (const std::wstring& candidate : candidates) {
        if (is_existing_file(candidate)) {
            return candidate;
        }
    }
    return L"";
}

std::wstring find_default_shell_command() {
    std::vector<std::wstring> candidates;
    std::wstring program_files = environment_value(L"ProgramFiles");
    std::wstring system_root = environment_value(L"SystemRoot");
    if (!program_files.empty()) {
        candidates.push_back(program_files + L"\\PowerShell\\7\\pwsh.exe");
    }
    if (!system_root.empty()) {
        candidates.push_back(system_root + L"\\System32\\WindowsPowerShell\\v1.0\\powershell.exe");
    }
    std::wstring shell_path = first_existing_file(candidates);
    if (shell_path.empty()) {
        log_error("shell_locator", "no PowerShell found in the whitelisted install paths");
        return L"";
    }
    return L"\"" + shell_path + L"\" -NoLogo";
}

}  // namespace witty
