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

bool join_command_line(const std::vector<std::string>& arguments, std::string& result) {
    result.clear();
    for (size_t index = 0; index < arguments.size(); ++index) {
        const std::string& argument = arguments[index];
        if (argument.find('"') != std::string::npos) {
            result.clear();
            return false;
        }
        if (index > 0) {
            result.push_back(' ');
        }
        bool needs_quotes = argument.empty() || argument.find_first_of(" \t") != std::string::npos;
        if (needs_quotes) {
            result.push_back('"');
            result += argument;
            result.push_back('"');
        } else {
            result += argument;
        }
    }
    return true;
}

}  // namespace witty
