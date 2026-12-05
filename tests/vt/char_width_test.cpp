// MODULE: tests/vt/char_width_test
// RESPONSIBILITY: Test the character width table.
// DEPENDS ON: vt/char_width.h
// EXPOSES: main
#include "check.h"
#include "vt/char_width.h"

namespace {

int test_ascii_and_latin_are_narrow() {
    CHECK(witty::char_width(U'a') == 1);
    CHECK(witty::char_width(U' ') == 1);
    CHECK(witty::char_width(U'å') == 1);
    CHECK(witty::char_width(U'─') == 1);  // box drawing
    CHECK(witty::char_width(U'α') == 1);  // Greek alpha
    return 0;
}

int test_cjk_and_emoji_are_wide() {
    CHECK(witty::char_width(U'中') == 2);    // CJK ideograph
    CHECK(witty::char_width(U'あ') == 2);    // hiragana
    CHECK(witty::char_width(U'가') == 2);    // hangul syllable
    CHECK(witty::char_width(U'Ａ') == 2);    // fullwidth A
    CHECK(witty::char_width(U'\U0001f600') == 2);  // grinning face
    CHECK(witty::char_width(U'\U0001f680') == 2);  // rocket
    CHECK(witty::char_width(U'\U00020000') == 2);  // CJK extension B
    CHECK(witty::char_width(U'✅') == 2);    // check mark button
    return 0;
}

int test_combining_marks_and_joiners_take_no_cell() {
    CHECK(witty::char_width(U'́') == 0);  // combining acute
    CHECK(witty::char_width(U'‍') == 0);  // zero width joiner
    CHECK(witty::char_width(U'️') == 0);  // variation selector 16
    CHECK(witty::char_width(U'\U0001f3fd') == 0);  // skin tone modifier
    CHECK(witty::char_width(U'⃣') == 0);  // combining enclosing keycap
    return 0;
}

}  // namespace

int main() {
    int failures = test_ascii_and_latin_are_narrow() + test_cjk_and_emoji_are_wide() +
                   test_combining_marks_and_joiners_take_no_cell();
    return failures == 0 ? 0 : 1;
}
