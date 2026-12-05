// MODULE: vt/graphics/inflate_bit_reader
// RESPONSIBILITY: Read bits and Huffman symbols from a deflate byte stream, remembering the first error.
// DEPENDS ON: vt/graphics/inflate_huffman.h
// EXPOSES: BitReader
#pragma once

#include <cstddef>
#include <string>

#include "vt/graphics/inflate_huffman.h"

namespace witty {

class BitReader {
public:
    BitReader(const std::string& input, size_t start) : input_(input), position_(start) {}

    // Reads `need` bits (0..15), least significant first. Returns 0 and sets the error at the end of input.
    int bits(int need);
    // Returns the decoded symbol, or -1 with the error set.
    int decode(const Huffman& table);
    // Drops buffered bits so that the next read starts at a byte boundary.
    void align_to_byte() {
        bit_buffer_ = 0;
        bit_count_ = 0;
    }
    // Sets the error unless one is already set; always returns false.
    bool fail(const char* message);

    const std::string& input() const { return input_; }
    size_t position() const { return position_; }
    void skip(size_t count) { position_ += count; }
    bool failed() const { return !error_.empty(); }
    const std::string& error() const { return error_; }

private:
    const std::string& input_;
    size_t position_;
    int bit_buffer_ = 0;
    int bit_count_ = 0;
    std::string error_;
};

}  // namespace witty
