// MODULE: render/image_pixels
// RESPONSIBILITY: The decoded, premultiplied BGRA pixels of a graphics-protocol image, kept in a small least-recently-used cache.
// DEPENDS ON: vt/graphics/visible_placements.h, render/png_decoder.h
// EXPOSES: decoded_image_pixels
#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "vt/graphics/visible_placements.h"

namespace witty {

// width * height * 4 bytes, B G R A, premultiplied. Null when the image cannot be shown (the reason is logged once).
const std::vector<std::uint8_t>* decoded_image_pixels(const std::shared_ptr<const Image>& image);

}  // namespace witty
