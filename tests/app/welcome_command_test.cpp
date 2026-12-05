// MODULE: tests/app/welcome_command_test
// RESPONSIBILITY: Test the cmd.exe command line that prints the welcome screen and then starts the shell.
// DEPENDS ON: app/welcome_command.h
// EXPOSES: main
#include <string>

#include "app/welcome_command.h"
#include "check.h"

namespace {

const std::wstring kCmd = L"C:\\Windows\\System32\\cmd.exe";
const std::wstring kCtl = L"C:\\Witty\\witty.exe";
const std::wstring kShell = L"\"C:\\Program Files\\PowerShell\\7\\pwsh.exe\" -NoLogo";

int test_command_has_the_expected_shape() {
    std::wstring command;
    std::string error;
    CHECK(witty::build_welcome_command(kCmd, kCtl, kShell, command, error));
    CHECK(error.empty());
    CHECK(command == L"\"C:\\Windows\\System32\\cmd.exe\" /d /s /c \"start \"\" /wait \"C:\\Witty\\witty.exe\" --welcome & " +
                         kShell + L"\"");
    return 0;
}

int test_parentheses_and_spaces_in_paths_are_allowed() {
    std::wstring command;
    std::string error;
    CHECK(witty::build_welcome_command(kCmd, L"C:\\Program Files (x86)\\Witty\\witty.exe", kShell, command, error));
    return 0;
}

int test_cmd_syntax_characters_are_refused() {
    const wchar_t* bad_names[] = {L"C:\\a&b\\witty.exe", L"C:\\a^b\\witty.exe", L"C:\\a%b\\witty.exe",
                                  L"C:\\a!b\\witty.exe", L"C:\\a|b\\witty.exe", L"C:\\a<b\\witty.exe",
                                  L"C:\\a>b\\witty.exe", L"C:\\a\"b\\witty.exe"};
    for (const wchar_t* bad : bad_names) {
        std::wstring command = L"unchanged";
        std::string error;
        CHECK(!witty::build_welcome_command(kCmd, bad, kShell, command, error));
        CHECK(!error.empty());
    }
    return 0;
}

int test_relative_paths_are_refused() {
    std::wstring command;
    std::string error;
    CHECK(!witty::build_welcome_command(kCmd, L"witty.exe", kShell, command, error));
    CHECK(!witty::build_welcome_command(L"cmd.exe", kCtl, kShell, command, error));
    CHECK(!witty::build_welcome_command(kCmd, L"\\\\server\\share\\witty.exe", kShell, command, error));
    return 0;
}

int test_empty_shell_command_is_refused() {
    std::wstring command;
    std::string error;
    CHECK(!witty::build_welcome_command(kCmd, kCtl, L"", command, error));
    CHECK(!error.empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_command_has_the_expected_shape() + test_parentheses_and_spaces_in_paths_are_allowed() +
                   test_cmd_syntax_characters_are_refused() + test_relative_paths_are_refused() +
                   test_empty_shell_command_is_refused();
    return failures == 0 ? 0 : 1;
}
