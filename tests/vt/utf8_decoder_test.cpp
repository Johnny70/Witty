// MODULE: tests/vt/utf8_decoder_test
// RESPONSIBILITY: Test incremental UTF-8 decoding including invalid input.
// DEPENDS ON: vt/utf8_decoder.h
// EXPOSES: main
#include <string>
#include <vector>

#include "check.h"
#include "vt/utf8_decoder.h"

namespace {

std::vector<char32_t> decode(const std::string& bytes) {
    witty::Utf8Decoder decoder;
    std::vector<char32_t> output;
    for (char byte : bytes) {
        decoder.feed(static_cast<std::uint8_t>(byte), output);
    }
    return output;
}

int test_ascii_and_multibyte() {
    std::vector<char32_t> output = decode("a\xC3\xA5\xE2\x82\xAC\xF0\x9F\x98\x80");
    CHECK(output.size() == 4);
    CHECK(output[0] == U'a' && output[1] == 0xE5 && output[2] == 0x20AC && output[3] == 0x1F600);
    return 0;
}

int test_split_sequence_across_feeds() {
    witty::Utf8Decoder decoder;
    std::vector<char32_t> output;
    decoder.feed(0xE2, output);
    decoder.feed(0x82, output);
    CHECK(output.empty());
    decoder.feed(0xAC, output);
    CHECK(output.size() == 1 && output[0] == 0x20AC);
    return 0;
}

int test_invalid_lead_byte_gives_replacement() {
    std::vector<char32_t> output = decode("\xFF");
    CHECK(output.size() == 1 && output[0] == witty::Utf8Decoder::kReplacement);
    return 0;
}

int test_interrupted_sequence_keeps_following_ascii() {
    std::vector<char32_t> output = decode("\xE2\x82x");
    CHECK(output.size() == 2);
    CHECK(output[0] == witty::Utf8Decoder::kReplacement && output[1] == U'x');
    return 0;
}

int test_overlong_and_surrogate_rejected() {
    std::vector<char32_t> overlong = decode("\xC0\x80");
    CHECK(overlong.size() == 1 && overlong[0] == witty::Utf8Decoder::kReplacement);
    std::vector<char32_t> surrogate = decode("\xED\xA0\x80");
    CHECK(surrogate.size() == 1 && surrogate[0] == witty::Utf8Decoder::kReplacement);
    return 0;
}

}  // namespace

int main() {
    int failures = test_ascii_and_multibyte() + test_split_sequence_across_feeds() +
                   test_invalid_lead_byte_gives_replacement() +
                   test_interrupted_sequence_keeps_following_ascii() +
                   test_overlong_and_surrogate_rejected();
    return failures == 0 ? 0 : 1;
}
