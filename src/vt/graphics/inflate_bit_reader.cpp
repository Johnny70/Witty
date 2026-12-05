// MODULE: vt/graphics/inflate_bit_reader
// RESPONSIBILITY: Implementation of BitReader.
// DEPENDS ON: vt/graphics/inflate_bit_reader.h
// EXPOSES: see inflate_bit_reader.h
#include "vt/graphics/inflate_bit_reader.h"

#include <cstdint>

namespace witty {

bool BitReader::fail(const char* message) {
    if (error_.empty()) {
        error_ = message;
    }
    return false;
}

int BitReader::bits(int need) {
    long value = bit_buffer_;
    while (bit_count_ < need) {
        if (position_ >= input_.size()) {
            fail("input ended early");
            return 0;
        }
        value |= static_cast<long>(static_cast<std::uint8_t>(input_[position_++])) << bit_count_;
        bit_count_ += 8;
    }
    bit_buffer_ = static_cast<int>(value >> need);
    bit_count_ -= need;
    return static_cast<int>(value & ((1L << need) - 1));
}

int BitReader::decode(const Huffman& table) {
    int code = 0;
    int first = 0;
    int index = 0;
    for (int length = 1; length <= kMaxBits; ++length) {
        code |= bits(1);
        if (failed()) {
            return -1;
        }
        int count = table.count[length];
        if (code - count < first) {
            return table.symbol[index + (code - first)];
        }
        index += count;
        first += count;
        first <<= 1;
        code <<= 1;
    }
    fail("bad huffman code");
    return -1;
}

}  // namespace witty
