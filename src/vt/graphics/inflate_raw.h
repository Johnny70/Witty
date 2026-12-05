// MODULE: vt/graphics/inflate_raw
// RESPONSIBILITY: Declare raw deflate decoding with a hard output limit.
// DEPENDS ON: (none)
// EXPOSES: raw_inflate
#pragma once

#include <cstddef>
#include <string>

namespace witty {

// Decodes the deflate stream starting at input[start]. On success `end_position` is the offset of
// the first byte after the stream. Fails (with `error` set) on corrupt data or output > max.
bool raw_inflate(const std::string& input, size_t start, size_t max_output_bytes, std::string& output,
                 size_t& end_position, std::string& error);

}  // namespace witty
