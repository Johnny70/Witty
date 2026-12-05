// MODULE: main
// RESPONSIBILITY: Program entrypoint.
// DEPENDS ON: app/application.h, app/command_line.h, ctl/live_usage.h, ctl/welcome_screen.h, log/crash_handler.h, log/log.h, settings_ui/settings_window.h
// EXPOSES: wWinMain
#include <windows.h>
#include <shellapi.h>

#include <string>
#include <vector>

#include "app/application.h"
#include "app/command_line.h"
#include "ctl/live_usage.h"
#include "ctl/welcome_screen.h"
#include "log/crash_handler.h"
#include "log/log.h"
#include "settings_ui/settings_window.h"

namespace {

// The arguments after the program name.
std::vector<std::wstring> read_arguments() {
    std::vector<std::wstring> arguments;
    int count = 0;
    LPWSTR* values = CommandLineToArgvW(GetCommandLineW(), &count);
    if (values == nullptr) {
        witty::log_error("main", "command line could not be read, error " + std::to_string(GetLastError()));
        return arguments;
    }
    for (int index = 1; index < count; ++index) {
        arguments.push_back(values[index]);
    }
    LocalFree(values);
    return arguments;
}

// `witty.exe --welcome` runs inside a pane (started by `cmd /c start /wait`). It has no console of its own,
// so it attaches to the console of its parent and prints the welcome screen there.
int print_welcome_into_parent_console() {
    if (AttachConsole(ATTACH_PARENT_PROCESS) == 0) {
        witty::log_error("main", "--welcome: no parent console to print to, error " + std::to_string(GetLastError()));
        return 1;
    }
    HANDLE output = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                OPEN_EXISTING, 0, nullptr);
    if (output == INVALID_HANDLE_VALUE) {
        witty::log_error("main", "--welcome: cannot open the console output, error " + std::to_string(GetLastError()));
        return 1;
    }
    SetStdHandle(STD_OUTPUT_HANDLE, output);
    int exit_code = witty::run_welcome_screen(true);
    CloseHandle(output);
    return exit_code;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    witty::install_crash_handler();
    witty::CommandLine command_line = witty::parse_command_line(read_arguments());
    for (const std::string& problem : command_line.problems) {
        witty::log_error("main", "command line: " + problem);
    }
    if (command_line.welcome_live_owner != 0) {
        return witty::run_live_usage(command_line.welcome_live_owner);
    }
    if (command_line.print_welcome) {
        return print_welcome_into_parent_console();
    }
    if (command_line.open_settings) {
        return witty::run_settings_window();
    }
    witty::Application application;
    application.set_start_directory(command_line.start_directory);
    return application.run();
}
