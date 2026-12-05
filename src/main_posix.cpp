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
    witty::Application application;
    application.set_start_directory(command_line.start_directory);
    return application.run();
}
