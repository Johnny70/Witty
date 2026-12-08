// MODULE: pty/command_line_split
// RESPONSIBILITY: Split a command line into program and arguments (spaces separate, double quotes group),
//                 and the reverse (join_command_line, for a caller building one from a known argv, e.g.
//                 CommandLine::exec_command).
// DEPENDS ON: standard library
// EXPOSES: split_command_line, join_command_line
#pragma once

#include <string>
#include <vector>

namespace witty {

// "a b" -> {a, b}; "\"a b\" c" -> {a b, c}. Quotes are removed. An unterminated quote runs to the end.
// Returns an empty list for an empty or blank line. No escapes, no variables, no globbing.
std::vector<std::string> split_command_line(const std::string& command_line);

// Builds a command line split_command_line can read back as exactly `arguments` (quotes an argument in
// double quotes when it contains a space, a tab, or is itself empty). Returns false (and clears `result`)
// if any argument contains a literal '"' - this format's quoting (no escapes) cannot represent one, and
// silently dropping or mangling it would run the wrong command.
bool join_command_line(const std::vector<std::string>& arguments, std::string& result);

}  // namespace witty
