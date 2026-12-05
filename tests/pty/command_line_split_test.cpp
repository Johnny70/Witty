// MODULE: tests/pty/command_line_split_test
// RESPONSIBILITY: Test splitting a command line into arguments.
// DEPENDS ON: pty/command_line_split.h
// EXPOSES: main
#include "check.h"
#include "pty/command_line_split.h"

namespace {

int test_spaces_separate_arguments() {
    std::vector<std::string> parts = witty::split_command_line("/bin/sh  -c   x");
    CHECK(parts.size() == 3 && parts[0] == "/bin/sh" && parts[1] == "-c" && parts[2] == "x");
    return 0;
}

int test_quotes_group_and_are_removed() {
    std::vector<std::string> parts = witty::split_command_line("\"/my dir/sh\" -l \"\" last");
    CHECK(parts.size() == 4 && parts[0] == "/my dir/sh" && parts[1] == "-l" && parts[2].empty() && parts[3] == "last");
    return 0;
}

int test_unterminated_quote_runs_to_the_end() {
    std::vector<std::string> parts = witty::split_command_line("a \"b c");
    CHECK(parts.size() == 2 && parts[1] == "b c");
    return 0;
}

int test_blank_line_gives_no_arguments() {
    CHECK(witty::split_command_line("").empty());
    CHECK(witty::split_command_line("  \t ").empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_spaces_separate_arguments() + test_quotes_group_and_are_removed() +
                   test_unterminated_quote_runs_to_the_end() + test_blank_line_gives_no_arguments();
    return failures == 0 ? 0 : 1;
}
