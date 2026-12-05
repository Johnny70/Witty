// MODULE: pty/command_line_split
// RESPONSIBILITY: Split a command line into program and arguments (spaces separate, double quotes group).
// DEPENDS ON: standard library
// EXPOSES: split_command_line
#pragma once

#include <string>
#include <vector>

namespace witty {

// "a b" -> {a, b}; "\"a b\" c" -> {a b, c}. Quotes are removed. An unterminated quote runs to the end.
// Returns an empty list for an empty or blank line. No escapes, no variables, no globbing.
std::vector<std::string> split_command_line(const std::string& command_line);

}  // namespace witty
