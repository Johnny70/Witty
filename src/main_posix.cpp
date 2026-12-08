// MODULE: main_posix
// RESPONSIBILITY: Program entrypoint on Linux.
// DEPENDS ON: app/application.h, app/command_line.h, text/text_encoding.h, log/log.h
// EXPOSES: main
#include <string>
#include <vector>

#include "app/application.h"
#include "app/command_line.h"
#include "config/config_loader.h"
#include "log/crash_handler.h"
#include "log/log.h"
#include "pty/command_line_split.h"
#include "settings_ui/config_opener.h"
#include "text/text_encoding.h"

int main(int argc, char** argv) {
    witty::install_crash_handler();
    std::vector<std::wstring> arguments;
    for (int index = 1; index < argc; ++index) {
        arguments.push_back(witty::utf16_from_utf8(argv[index]));
    }
    witty::CommandLine command_line = witty::parse_command_line(arguments);
    for (const std::string& problem : command_line.problems) {
        witty::log_error("main", "command line: " + problem);
    }
    if (command_line.open_settings) {
        return witty::open_config_in_editor(witty::default_config_path());
    }
    if (command_line.welcome_live_owner != 0 || command_line.print_welcome) {
        witty::log_error("main", "--welcome and live usage are not available on Linux yet");
        return 1;
    }
    if (command_line.exec_requested && command_line.exec_command.empty()) {
        // "--exec" was given with nothing after it - parse_command_line already logged why, via
        // the loop above. An explicitly requested --exec that can't run must fail loudly, not
        // silently fall back to an ordinary shell the caller never asked for.
        return 1;
    }
    witty::Application application;
    application.set_start_directory(command_line.start_directory);
    if (!command_line.exec_command.empty()) {
        std::string joined;
        if (!witty::join_command_line(command_line.exec_command, joined)) {
            witty::log_error("main", "--exec: an argument contains a double quote, which cannot be represented");
            return 1;
        }
        application.set_start_command_line(witty::utf16_from_utf8(joined));
    }
    return application.run();
}
