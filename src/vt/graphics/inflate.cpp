// MODULE: vt/graphics/inflate
// RESPONSIBILITY: Implementation of zlib_inflate (canonical Huffman decoding, after zlib's puff).
// DEPENDS ON: vt/graphics/inflate.h, vt/graphics/inflate_raw.h
// EXPOSES: see inflate.h
#include "vt/graphics/inflate.h"

#include <cstdint>

#include "vt/graphics/inflate_raw.h"

namespace witty {

namespace {

std::uint32_t adler32(const std::string& data) {
    std::uint32_t low = 1;
    std::uint32_t high = 0;
    for (char byte : data) {
        low = (low + static_cast<std::uint8_t>(byte)) % 65521;
        high = (high + low) % 65521;
    }
    return (high << 16) | low;
}

}  // namespace

bool zlib_inflate(const std::string& input, size_t max_output_bytes, std::string& output,
                  std::string& error) {
    output.clear();
    if (input.size() < 6) {
        error = "zlib data too short";
        return false;
    }
    unsigned cmf = static_cast<std::uint8_t>(input[0]);
    unsigned flags = static_cast<std::uint8_t>(input[1]);
    if ((cmf & 0x0F) != 8 || ((cmf << 8) | flags) % 31 != 0 || (flags & 0x20) != 0) {
        error = "unsupported zlib header";
        return false;
    }
    size_t tail = 0;
    if (!raw_inflate(input, 2, max_output_bytes, output, tail, error)) {
        output.clear();
        return false;
    }
    if (tail + 4 > input.size()) {
        output.clear();
        error = "missing zlib checksum";
        return false;
    }
    std::uint32_t expected = 0;
    for (size_t index = 0; index < 4; ++index) {
        expected = (expected << 8) | static_cast<std::uint8_t>(input[tail + index]);
    }
    if (expected != adler32(output)) {
        output.clear();
        error = "zlib checksum mismatch";
        return false;
    }
    return true;
}

}  // namespace witty
