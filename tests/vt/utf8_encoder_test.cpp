// MODULE: tests/vt/utf8_encoder_test
// RESPONSIBILITY: Test UTF-8 encoding of codepoints.
// DEPENDS ON: vt/utf8_encoder.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/utf8_encoder.h"

namespace {

std::string encode(char32_t codepoint) {
    std::string output;
    witty::append_utf8(output, codepoint);
    return output;
}

int test_all_lengths() {
    CHECK(encode(U'A') == "A");
    CHECK(encode(0xE9) == "\xC3\xA9");
    CHECK(encode(0x20AC) == "\xE2\x82\xAC");
    CHECK(encode(0x1F600) == "\xF0\x9F\x98\x80");
    return 0;
}

int test_invalid_becomes_replacement_character() {
    CHECK(encode(0xD800) == "\xEF\xBF\xBD");
    CHECK(encode(0x110000) == "\xEF\xBF\xBD");
    return 0;
}

}  // namespace

int main() {
    int failures = test_all_lengths() + test_invalid_becomes_replacement_character();
    return failures == 0 ? 0 : 1;
}
