// MODULE: tests/text/percent_codec_test
// RESPONSIBILITY: Test percent encoding and decoding.
// DEPENDS ON: text/percent_codec.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "text/percent_codec.h"

namespace {

int test_encode_keeps_plain_characters_and_escapes_the_rest() {
    CHECK(witty::percent_encode("C:/Users/me/a-b_c.d~") == "C:/Users/me/a-b_c.d~");
    CHECK(witty::percent_encode("My Dir") == "My%20Dir");
    CHECK(witty::percent_encode("100%") == "100%25");
    CHECK(witty::percent_encode("\xC3\xA5") == "%C3%A5");
    CHECK(witty::percent_encode("").empty());
    return 0;
}

int test_decode_reverses_encode() {
    std::string decoded;
    for (std::string text : {std::string("C:/My Dir/\xC3\xA5\xC3\xA4"), std::string("a%b"), std::string("")}) {
        CHECK(witty::percent_decode(witty::percent_encode(text), decoded));
        CHECK(decoded == text);
    }
    CHECK(witty::percent_decode("%41%62", decoded) && decoded == "Ab");
    CHECK(witty::percent_decode("%4a", decoded) && decoded == "J");
    return 0;
}

int test_decode_refuses_bad_input() {
    std::string decoded = "keep";
    CHECK(!witty::percent_decode("%", decoded) && decoded.empty());
    CHECK(!witty::percent_decode("%4", decoded));
    CHECK(!witty::percent_decode("%zz", decoded));
    CHECK(!witty::percent_decode("a%00b", decoded));
    CHECK(!witty::percent_decode("a%0Ab", decoded));
    CHECK(!witty::percent_decode("a%7Fb", decoded));
    CHECK(!witty::percent_decode(std::string("a\x01", 2), decoded));
    return 0;
}

}  // namespace

int main() {
    int failures = test_encode_keeps_plain_characters_and_escapes_the_rest() + test_decode_reverses_encode() +
                   test_decode_refuses_bad_input();
    return failures == 0 ? 0 : 1;
}
