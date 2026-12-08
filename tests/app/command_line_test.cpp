// MODULE: tests/app/command_line_test
// RESPONSIBILITY: Test reading the start arguments.
// DEPENDS ON: app/command_line.h
// EXPOSES: main
#include "app/command_line.h"
#include "check.h"

namespace {

int test_no_arguments_gives_defaults() {
    witty::CommandLine line = witty::parse_command_line({});
    CHECK(line.start_directory.empty() && line.problems.empty());
    return 0;
}

int test_cwd_takes_the_next_argument() {
    witty::CommandLine line = witty::parse_command_line({L"--cwd", L"C:\\My Dir"});
    CHECK(line.start_directory == "C:\\My Dir" && line.problems.empty());
    return 0;
}

int test_bad_arguments_are_reported_and_ignored() {
    witty::CommandLine line = witty::parse_command_line({L"--bogus", L"--cwd"});
    CHECK(line.start_directory.empty() && line.problems.size() == 2);
    CHECK(line.problems[0].find("--bogus") != std::string::npos);
    return 0;
}

int test_settings_flag_is_read() {
    witty::CommandLine line = witty::parse_command_line({L"--settings"});
    CHECK(line.open_settings && line.problems.empty());
    CHECK(!witty::parse_command_line({}).open_settings);
    return 0;
}

int test_welcome_live_takes_a_process_id() {
    witty::CommandLine line = witty::parse_command_line({L"--welcome-live", L"4242"});
    CHECK(line.welcome_live_owner == 4242 && line.problems.empty());
    CHECK(witty::parse_command_line({}).welcome_live_owner == 0);
    witty::CommandLine bad = witty::parse_command_line({L"--welcome-live", L"12ab"});
    CHECK(bad.welcome_live_owner == 0 && bad.problems.size() == 2);
    return 0;
}

int test_exec_takes_the_rest_of_the_line() {
    witty::CommandLine line = witty::parse_command_line({L"--exec", L"/bin/bash", L"-c", L"echo hi"});
    CHECK(line.exec_requested && line.problems.empty());
    CHECK(line.exec_command.size() == 3 && line.exec_command[0] == "/bin/bash" &&
          line.exec_command[1] == "-c" && line.exec_command[2] == "echo hi");
    return 0;
}

// Catches: --exec treating a later "--cwd"-looking argument as a real Witty option instead of
// part of the command being run - kitty's own -e and a shell's -c both consume everything that
// follows literally, and a caller building the argv (see src/app/command_line.h's own doc
// comment) must be able to rely on that, not have it silently reinterpreted.
int test_exec_swallows_later_flag_like_arguments() {
    witty::CommandLine line = witty::parse_command_line({L"--exec", L"/bin/sh", L"-c", L"--settings"});
    CHECK(line.exec_command.size() == 3 && line.exec_command[2] == "--settings");
    CHECK(!line.open_settings);
    return 0;
}

int test_exec_with_nothing_after_it_is_reported() {
    witty::CommandLine line = witty::parse_command_line({L"--exec"});
    CHECK(line.exec_requested && line.exec_command.empty());
    CHECK(line.problems.size() == 1 && line.problems[0].find("--exec") != std::string::npos);
    return 0;
}

int test_no_exec_leaves_defaults() {
    witty::CommandLine line = witty::parse_command_line({});
    CHECK(!line.exec_requested && line.exec_command.empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_no_arguments_gives_defaults() + test_cwd_takes_the_next_argument() +
                   test_bad_arguments_are_reported_and_ignored() + test_settings_flag_is_read() +
                   test_welcome_live_takes_a_process_id() + test_exec_takes_the_rest_of_the_line() +
                   test_exec_swallows_later_flag_like_arguments() + test_exec_with_nothing_after_it_is_reported() +
                   test_no_exec_leaves_defaults();
    return failures == 0 ? 0 : 1;
}
