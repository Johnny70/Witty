// MODULE: tests/text/text_encoding_test
// RESPONSIBILITY: Test UTF-16/UTF-8/codepoint conversions.
// DEPENDS ON: text/text_encoding.h
// EXPOSES: main
#include "check.h"
#include "text/text_encoding.h"

namespace {

int test_utf8_from_utf16() {
    CHECK(witty::utf8_from_utf16(L"aå€") == "a\xC3\xA5\xE2\x82\xAC");
    CHECK(witty::utf8_from_utf16(L"\xD83D\xDE00") == "\xF0\x9F\x98\x80");
    CHECK(witty::utf8_from_utf16(L"").empty());
    return 0;
}

int test_utf16_from_utf8() {
    CHECK(witty::utf16_from_utf8("a\xC3\xA5\xF0\x9F\x98\x80") == L"aå\xD83D\xDE00");
    CHECK(witty::utf16_from_utf8("").empty());
    CHECK(witty::utf16_from_utf8("\xFF").empty());
    return 0;
}

int test_unpaired_surrogate_gives_empty() {
    CHECK(witty::utf8_from_utf16(L"\xD83D").empty());
    return 0;
}

int test_utf16_from_codepoint() {
    CHECK(witty::utf16_from_codepoint(U'a') == L"a");
    CHECK(witty::utf16_from_codepoint(0x1F600) == L"\xD83D\xDE00");
    CHECK(witty::utf16_from_codepoint(0xD800) == L"\xFFFD");
    CHECK(witty::utf16_from_codepoint(0x110000) == L"\xFFFD");
    return 0;
}

}  // namespace

int main() {
    int failures = test_utf8_from_utf16() + test_utf16_from_utf8() +
                   test_unpaired_surrogate_gives_empty() +
                   test_utf16_from_codepoint();
    return failures == 0 ? 0 : 1;
}
