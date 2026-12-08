// MODULE: app/command_line
// RESPONSIBILITY: Implementation of parse_command_line.
// DEPENDS ON: app/command_line.h, text/text_encoding.h
// EXPOSES: see command_line.h
#include "app/command_line.h"

#include "text/text_encoding.h"

namespace witty {

namespace {

constexpr size_t kMaxProcessIdDigits = 10;

// A process id written in decimal digits only; 0 for anything else.
unsigned long parse_process_id(const std::wstring& text) {
    if (text.empty() || text.size() > kMaxProcessIdDigits) {
        return 0;
    }
    unsigned long value = 0;
    for (wchar_t character : text) {
        if (character < L'0' || character > L'9') {
            return 0;
        }
        value = value * 10 + static_cast<unsigned long>(character - L'0');
    }
    return value;
}

}  // namespace

CommandLine parse_command_line(const std::vector<std::wstring>& arguments) {
    CommandLine result;
    for (size_t index = 0; index < arguments.size(); ++index) {
        if (arguments[index] == L"--settings") {
            result.open_settings = true;
            continue;
        }
        if (arguments[index] == L"--welcome") {
            result.print_welcome = true;
            continue;
        }
        if (arguments[index] == L"--welcome-live") {
            unsigned long owner = index + 1 < arguments.size() ? parse_process_id(arguments[index + 1]) : 0;
            if (owner == 0) {
                result.problems.push_back("--welcome-live needs a process id");
                continue;
            }
            ++index;
            result.welcome_live_owner = owner;
            continue;
        }
        if (arguments[index] == L"--exec") {
            result.exec_requested = true;
            // Consumes every remaining argument literally, even one that looks like a Witty
            // option - matches a shell's own -c and kitty's -e: once --exec is seen, the rest of
            // the line belongs to the command being run, not to Witty itself.
            for (size_t remaining = index + 1; remaining < arguments.size(); ++remaining) {
                result.exec_command.push_back(utf8_from_utf16(arguments[remaining]));
            }
            if (result.exec_command.empty()) {
                result.problems.push_back("--exec needs a command");
            }
            break;
        }
        if (arguments[index] != L"--cwd") {
            result.problems.push_back("unknown argument: " + utf8_from_utf16(arguments[index]));
            continue;
        }
        if (index + 1 >= arguments.size()) {
            result.problems.push_back("--cwd needs a folder");
            continue;
        }
        ++index;
        result.start_directory = utf8_from_utf16(arguments[index]);
    }
    return result;
}

}  // namespace witty
