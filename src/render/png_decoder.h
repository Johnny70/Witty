// MODULE: render/png_decoder
// RESPONSIBILITY: Decode PNG bytes into premultiplied BGRA pixels (Windows Imaging Component; libpng in png_decoder_posix.cpp).
// DEPENDS ON: Windows Imaging Component (windowscodecs), COM
// EXPOSES: decode_png_to_bgra
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace witty {

// The decoded size must equal `width` x `height` (taken from the PNG header by the caller).
// Returns false and fills `error` when the data is not a decodable PNG or the size differs.
bool decode_png_to_bgra(const std::string& png, int width, int height,
                        std::vector<std::uint8_t>& pixels, std::string& error);

}  // namespace witty
