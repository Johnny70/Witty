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
    // --exec <program> [args...]: run this instead of the usual shell in the first tab, then behave like any
    // other shell exiting (closing the pane/tab/window per the normal rules) - for a caller that wants to show
    // one command running VISIBLY (a password prompt, a progress bar) without writing its own terminal.
    // UTF-8, one argument per entry, program first; empty = not given. Consumes every argument after --exec
    // literally (nothing past it is parsed as a Witty option, matching how a shell's own -c works) - this is
    // why it's always the last option on the line. `program` must be an absolute path (the pty layer never
    // searches PATH, by design - see pty/shell_locator.h's own header comment); a relative one is refused
    // later, when the pane actually tries to start, not here.
    std::vector<std::string> exec_command;
    bool exec_requested = false;  // true as soon as --exec is seen, even if exec_command ends up empty
    std::vector<std::string> problems;  // one line per refused argument
};

// `arguments` are the arguments after the program name. Options: `--cwd <folder>`
// (used by the "Open Witty here" menu entry), `--settings`, `--welcome`, `--welcome-live <process id>` and
// `--exec <program> [args...]` (see CommandLine::exec_command). Anything else is reported in `problems` and
// ignored.
CommandLine parse_command_line(const std::vector<std::wstring>& arguments);

}  // namespace witty
