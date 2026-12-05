// MODULE: app/command_line
// RESPONSIBILITY: Read the arguments Witty was started with.
// DEPENDS ON: standard library
// EXPOSES: CommandLine, parse_command_line
#pragma once

#include <string>
#include <vector>

namespace witty {

struct CommandLine {
    std::string start_directory;       // UTF-8; empty = default folder. Checked later by checked_start_directory.
    bool open_settings = false;        // --settings: show only the settings window
    bool print_welcome = false;        // --welcome: print the welcome screen into the parent console and exit
    unsigned long welcome_live_owner = 0;  // --welcome-live <pid>: keep the usage bars of the welcome screen updated in that console
    std::vector<std::string> problems;  // one line per refused argument
};

// `arguments` are the arguments after the program name. Options: `--cwd <folder>`
// (used by the "Open Witty here" menu entry), `--settings`, `--welcome` and `--welcome-live <process id>`. Anything else is reported in `problems` and ignored.
CommandLine parse_command_line(const std::vector<std::wstring>& arguments);

}  // namespace witty
