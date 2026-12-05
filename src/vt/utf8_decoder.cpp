// MODULE: vt/utf8_decoder
// RESPONSIBILITY: Implementation of the incremental UTF-8 decoder.
// DEPENDS ON: vt/utf8_decoder.h
// EXPOSES: see utf8_decoder.h
#include "vt/utf8_decoder.h"

namespace witty {

char32_t Utf8Decoder::finish_sequence() const {
    bool is_overlong = value_ < minimum_value_;
    bool is_surrogate = value_ >= 0xD800 && value_ <= 0xDFFF;
    bool is_too_large = value_ > 0x10FFFF;
    if (is_overlong || is_surrogate || is_too_large) {
        return kReplacement;
    }
    return value_;
}

void Utf8Decoder::feed(std::uint8_t byte, std::vector<char32_t>& output) {
    if (remaining_continuations_ > 0) {
        if ((byte & 0xC0) == 0x80) {
            value_ = (value_ << 6) | (byte & 0x3F);
            --remaining_continuations_;
            if (remaining_continuations_ == 0) {
                output.push_back(finish_sequence());
            }
            return;
        }
        remaining_continuations_ = 0;
        output.push_back(kReplacement);
    }

    if (byte < 0x80) {
        output.push_back(byte);
    } else if ((byte & 0xE0) == 0xC0) {
        remaining_continuations_ = 1;
        value_ = byte & 0x1F;
        minimum_value_ = 0x80;
    } else if ((byte & 0xF0) == 0xE0) {
        remaining_continuations_ = 2;
        value_ = byte & 0x0F;
        minimum_value_ = 0x800;
    } else if ((byte & 0xF8) == 0xF0) {
        remaining_continuations_ = 3;
        value_ = byte & 0x07;
        minimum_value_ = 0x10000;
    } else {
        output.push_back(kReplacement);
    }
}

}  // namespace witty
