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

int test_join_quotes_only_arguments_with_whitespace() {
    std::string result;
    CHECK(witty::join_command_line({"/bin/bash", "-c", "echo hi"}, result));
    CHECK(result == "/bin/bash -c \"echo hi\"");
    return 0;
}

// The actual correctness invariant join_command_line exists for: whatever it produces,
// split_command_line must read back as the exact original arguments - this is what
// CommandLine::exec_command relies on end to end (parse --exec, join, later re-split for the pty).
int test_join_then_split_round_trips() {
    std::vector<std::string> original = {"/bin/bash", "-c", "echo 'a b' && sudo dd if=/dev/sdb",
                                         "", "no-spaces-here"};
    std::string joined;
    CHECK(witty::join_command_line(original, joined));
    CHECK(witty::split_command_line(joined) == original);
    return 0;
}

// Catches: silently dropping or mis-splitting a literal double quote instead of refusing -
// this format has no escape for one (see command_line_split.h's own doc comment), so producing
// a joined string anyway would run a different command than the caller asked for, unnoticed.
int test_join_refuses_an_embedded_double_quote() {
    std::string result = "not touched";
    CHECK(!witty::join_command_line({"echo", "say \"hi\""}, result));
    CHECK(result.empty());
    return 0;
}

int test_join_empty_list_gives_empty_string() {
    std::string result = "not touched";
    CHECK(witty::join_command_line({}, result));
    CHECK(result.empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_spaces_separate_arguments() + test_quotes_group_and_are_removed() +
                   test_unterminated_quote_runs_to_the_end() + test_blank_line_gives_no_arguments() +
                   test_join_quotes_only_arguments_with_whitespace() + test_join_then_split_round_trips() +
                   test_join_refuses_an_embedded_double_quote() + test_join_empty_list_gives_empty_string();
    return failures == 0 ? 0 : 1;
}
