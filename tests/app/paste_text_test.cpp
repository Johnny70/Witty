// MODULE: tests/app/paste_text_test
// RESPONSIBILITY: Test sanitizing of pasted text.
// DEPENDS ON: app/paste_text.h
// EXPOSES: main
#include <string>

#include "app/paste_text.h"
#include "check.h"

namespace {

int test_line_ends_become_carriage_return() {
    CHECK(witty::prepare_paste_text("a\nb\r\nc", false) == "a\rb\rc");
    return 0;
}

int test_control_characters_are_removed() {
    CHECK(witty::prepare_paste_text("a\x1b[31m\x03\x7f" "b\tc", false) == "a[31mb\tc");
    return 0;
}

int test_bracketed_paste_wraps_and_cannot_be_closed_early() {
    CHECK(witty::prepare_paste_text("hi", true) == "\x1b[200~hi\x1b[201~");
    CHECK(witty::prepare_paste_text("x\x1b[201~y", true) == "\x1b[200~x[201~y\x1b[201~");
    return 0;
}

int test_empty_input_gives_empty_output() {
    CHECK(witty::prepare_paste_text("", true).empty());
    return 0;
}

int test_utf8_is_kept() {
    CHECK(witty::prepare_paste_text("\xC3\xA9", false) == "\xC3\xA9");
    return 0;
}

}  // namespace

int main() {
    int failures = test_line_ends_become_carriage_return() + test_control_characters_are_removed() +
                   test_bracketed_paste_wraps_and_cannot_be_closed_early() +
                   test_empty_input_gives_empty_output() + test_utf8_is_kept();
    return failures == 0 ? 0 : 1;
}
