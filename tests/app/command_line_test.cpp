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

}  // namespace

int main() {
    int failures = test_no_arguments_gives_defaults() + test_cwd_takes_the_next_argument() +
                   test_bad_arguments_are_reported_and_ignored() + test_settings_flag_is_read() +
                   test_welcome_live_takes_a_process_id();
    return failures == 0 ? 0 : 1;
}
