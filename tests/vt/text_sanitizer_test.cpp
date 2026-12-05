// MODULE: tests/vt/text_sanitizer_test
// RESPONSIBILITY: Test sanitizing untrusted text.
// DEPENDS ON: vt/text_sanitizer.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/text_sanitizer.h"

namespace {

int test_controls_are_dropped() {
    CHECK(witty::sanitize_text(std::string("a\x01\x1b\x7f" "b\tc\n"), false, 100) == "abc");
    CHECK(witty::sanitize_text("a\xC2\x85" "b", false, 100) == "ab");  // U+0085 is a C1 control
    return 0;
}

int test_line_breaks_and_tabs_can_be_kept() {
    CHECK(witty::sanitize_text(std::string("a\tb\r\nc\x01"), true, 100) == "a\tb\r\nc");
    return 0;
}

int test_invalid_utf8_becomes_replacement() {
    CHECK(witty::sanitize_text("\xff" "a", false, 100) == "\xEF\xBF\xBD" "a");
    return 0;
}

int test_limit_never_splits_a_character() {
    CHECK(witty::sanitize_text("ab\xC3\xA5" "cd", false, 3) == "ab");
    CHECK(witty::sanitize_text("ab\xC3\xA5" "cd", false, 4) == "ab\xC3\xA5");
    CHECK(witty::sanitize_text("abc", false, 0).empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_controls_are_dropped() + test_line_breaks_and_tabs_can_be_kept() +
                   test_invalid_utf8_becomes_replacement() + test_limit_never_splits_a_character();
    return failures == 0 ? 0 : 1;
}
