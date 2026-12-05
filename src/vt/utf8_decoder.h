// MODULE: vt/utf8_decoder
// RESPONSIBILITY: Incrementally decode a UTF-8 byte stream into codepoints.
// DEPENDS ON: standard library
// EXPOSES: Utf8Decoder
#pragma once

#include <cstdint>
#include <vector>

namespace witty {

// Invalid, overlong, surrogate and out-of-range sequences produce U+FFFD.
class Utf8Decoder {
public:
    static constexpr char32_t kReplacement = 0xFFFD;

    // Appends zero, one or two codepoints to `output` for the given byte.
    void feed(std::uint8_t byte, std::vector<char32_t>& output);

private:
    char32_t finish_sequence() const;

    int remaining_continuations_ = 0;
    char32_t value_ = 0;
    char32_t minimum_value_ = 0;
};

}  // namespace witty
