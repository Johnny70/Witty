// MODULE: tests/app/paste_confirmation_test
// RESPONSIBILITY: Test when a multi-line paste has to be confirmed.
// DEPENDS ON: app/paste_confirmation.h
// EXPOSES: main
#include "app/paste_confirmation.h"
#include "check.h"

namespace {

int test_lines_are_counted_for_all_line_end_styles() {
    CHECK(witty::paste_line_count("") == 1);
    CHECK(witty::paste_line_count("ls") == 1);
    CHECK(witty::paste_line_count("ls\n") == 1);
    CHECK(witty::paste_line_count("ls\r\n") == 1);
    CHECK(witty::paste_line_count("a\nb") == 2);
    CHECK(witty::paste_line_count("a\r\nb\r\nc\r\n") == 3);
    CHECK(witty::paste_line_count("a\rb") == 2);
    return 0;
}

int test_confirmation_only_for_multiline_without_bracketed_paste() {
    CHECK(witty::paste_needs_confirmation("a\nb", false, true));
    CHECK(!witty::paste_needs_confirmation("a\nb", true, true));
    CHECK(!witty::paste_needs_confirmation("a\nb", false, false));
    CHECK(!witty::paste_needs_confirmation("ls\n", false, true));
    return 0;
}

}  // namespace

int main() {
    int failures = test_lines_are_counted_for_all_line_end_styles() + test_confirmation_only_for_multiline_without_bracketed_paste();
    return failures == 0 ? 0 : 1;
}
