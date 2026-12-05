// MODULE: tests/window/alt_meta_test
// RESPONSIBILITY: Test Alt-as-Meta encoding and AltGr detection.
// DEPENDS ON: window/alt_meta.h
// EXPOSES: main
#include "check.h"
#include "window/alt_meta.h"

namespace {

int test_printable_characters_get_an_escape_prefix() {
    CHECK(witty::encode_alt_character(L'b') == "\x1b" "b");
    CHECK(witty::encode_alt_character(L'.') == "\x1b.");
    CHECK(witty::encode_alt_character(0x00E5) == "\x1b\xC3\xA5");  // a with ring above, UTF-8
    return 0;
}

int test_space_controls_delete_and_surrogates_are_left_to_windows() {
    CHECK(witty::encode_alt_character(L' ').empty());
    CHECK(witty::encode_alt_character(0x01).empty());
    CHECK(witty::encode_alt_character(0x7f).empty());
    CHECK(witty::encode_alt_character(0xD83D).empty());
    return 0;
}

int test_ctrl_and_alt_together_is_alt_gr() {
    CHECK(witty::is_alt_gr(true, true));
    CHECK(!witty::is_alt_gr(true, false) && !witty::is_alt_gr(false, true) && !witty::is_alt_gr(false, false));
    return 0;
}

}  // namespace

int main() {
    int failures = test_printable_characters_get_an_escape_prefix() +
                   test_space_controls_delete_and_surrogates_are_left_to_windows() + test_ctrl_and_alt_together_is_alt_gr();
    return failures == 0 ? 0 : 1;
}
