// MODULE: ctl/live_usage
// RESPONSIBILITY: Implementation of run_live_usage and launch_live_usage.
// DEPENDS ON: ctl/live_usage.h, ctl/usage_locator.h, ctl/console_output.h, welcome/welcome_usage.h, welcome/system_stats.h
// EXPOSES: see live_usage.h
#include "ctl/live_usage.h"

#include <windows.h>

#include <string>

#include "ctl/console_output.h"
#include "ctl/usage_locator.h"
#include "log/log.h"
#include "paths/user_folders.h"
#include "welcome/system_stats.h"
#include "welcome/welcome_text.h"
#include "welcome/welcome_usage.h"

namespace witty {

namespace {

constexpr DWORD kMaxConsoleProcesses = 16;

// True while a process other than this one is attached to the console (the shell, or cmd.exe around it).
bool others_in_console() {
    DWORD ids[kMaxConsoleProcesses];
    DWORD count = GetConsoleProcessList(ids, kMaxConsoleProcesses);
    return count > 1;
}

// Another process attached to this console, 0 when there is none.
DWORD other_console_process() {
    DWORD ids[kMaxConsoleProcesses];
    DWORD count = GetConsoleProcessList(ids, kMaxConsoleProcesses);
    for (DWORD index = 0; index < count && index < kMaxConsoleProcesses; ++index) {
        if (ids[index] != GetCurrentProcessId()) {
            return ids[index];
        }
    }
    return 0;
}

}  // namespace

int run_live_usage(unsigned long console_owner) {
    if (AttachConsole(console_owner) == 0) {
        log_error("live_usage", "cannot attach to the console of process " + std::to_string(console_owner) +
                                    ", error " + std::to_string(GetLastError()));
        return 1;
    }
    HANDLE output = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                OPEN_EXISTING, 0, nullptr);
    if (output == INVALID_HANDLE_VALUE) {
        log_error("live_usage", "cannot open the console output, error " + std::to_string(GetLastError()));
        return 1;
    }
    SetStdHandle(STD_OUTPUT_HANDLE, output);
    WelcomeFacts facts;
    facts.columns = console_columns();
    int usage_column = build_welcome_screen(facts).usage_column;
    ConsoleOutput console;
    int exit_code = 0;
    while (others_in_console()) {
        read_system_facts(facts);  // takes about 250 ms, which is also the pause between redraws
        // The row is looked up only now: the screen may have scrolled during the measurement above.
        std::optional<int> row = find_usage_window_row(output, usage_column);
        if (!row.has_value()) {
            break;
        }
        if (!console.write(usage_overwrite_text(*row, usage_column, facts))) {
            exit_code = 1;
            break;
        }
    }
    CloseHandle(output);
    return exit_code;
}

bool launch_live_usage() {
    DWORD owner = other_console_process();
    std::wstring path = own_executable_path().wstring();
    if (owner == 0 || path.empty()) {
        log_error("live_usage", "no console owner or own path unavailable");
        return false;
    }
    std::wstring command_line = L"\"" + path + L"\" --welcome-live " + std::to_wstring(owner);
    STARTUPINFOW startup = {};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process = {};
    if (CreateProcessW(path.c_str(), command_line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process) == 0) {
        log_error("live_usage", "CreateProcess failed, error " + std::to_string(GetLastError()));
        return false;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

}  // namespace witty
