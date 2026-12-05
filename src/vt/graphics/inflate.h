// MODULE: vt/graphics/inflate
// RESPONSIBILITY: Decompress zlib data (RFC 1950/1951) with a hard output size limit.
// DEPENDS ON: standard library
// EXPOSES: zlib_inflate
#pragma once

#include <cstddef>
#include <string>

namespace witty {

// Returns false and fills `error` when the data is malformed, uses a preset dictionary,
// fails its checksum or would produce more than `max_output_bytes`. `output` is then empty.
bool zlib_inflate(const std::string& input, size_t max_output_bytes, std::string& output,
                  std::string& error);

}  // namespace witty
