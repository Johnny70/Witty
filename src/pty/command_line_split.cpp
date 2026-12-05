// MODULE: pty/command_line_split
// RESPONSIBILITY: Implementation of split_command_line.
// DEPENDS ON: pty/command_line_split.h
// EXPOSES: see command_line_split.h
#include "pty/command_line_split.h"

namespace witty {

std::vector<std::string> split_command_line(const std::string& command_line) {
    std::vector<std::string> arguments;
    std::string current;
    bool in_quotes = false;
    bool has_current = false;
    for (char character : command_line) {
        if (character == '"') {
            in_quotes = !in_quotes;
            has_current = true;
        } else if ((character == ' ' || character == '\t') && !in_quotes) {
            if (has_current) {
                arguments.push_back(current);
                current.clear();
                has_current = false;
            }
        } else {
            current.push_back(character);
            has_current = true;
        }
    }
    if (has_current) {
        arguments.push_back(current);
    }
    return arguments;
}

}  // namespace witty
