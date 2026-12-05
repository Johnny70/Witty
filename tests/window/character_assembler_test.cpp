// MODULE: tests/window/character_assembler_test
// RESPONSIBILITY: Test UTF-16 to UTF-8 assembly of WM_CHAR units.
// DEPENDS ON: window/character_assembler.h
// EXPOSES: main
#include "check.h"
#include "window/character_assembler.h"

namespace {

int test_bmp_character() {
    witty::CharacterAssembler assembler;
    std::string utf8;
    CHECK(assembler.feed(L'å', utf8));
    CHECK(utf8 == "\xc3\xa5");
    return 0;
}

int test_surrogate_pair_is_one_character() {
    witty::CharacterAssembler assembler;
    std::string utf8;
    CHECK(!assembler.feed(0xD83D, utf8));
    CHECK(assembler.feed(0xDE00, utf8));  // U+1F600
    CHECK(utf8 == "\xf0\x9f\x98\x80");
    return 0;
}

int test_lone_low_surrogate_is_dropped() {
    witty::CharacterAssembler assembler;
    std::string utf8;
    CHECK(!assembler.feed(0xDE00, utf8));
    CHECK(assembler.feed(L'a', utf8) && utf8 == "a");
    return 0;
}

}  // namespace

int main() {
    int failures = test_bmp_character() + test_surrogate_pair_is_one_character() +
                   test_lone_low_surrogate_is_dropped();
    return failures == 0 ? 0 : 1;
}
