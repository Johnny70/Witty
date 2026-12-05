// MODULE: vt/graphics/graphics_decoder
// RESPONSIBILITY: Turn a transmitted payload (base64, optional zlib, RGB/RGBA/PNG) into an Image.
// DEPENDS ON: vt/graphics/graphics_command.h, vt/graphics/image.h, base64, inflate
// EXPOSES: decode_image
#pragma once

#include <string>

#include "vt/graphics/graphics_command.h"
#include "vt/graphics/image.h"

namespace witty {

// `base64_payload` is the complete payload (all chunks joined). On failure returns false and
// sets `error` to a protocol error text such as "EINVAL:width and height are required".
// PNG data is validated (signature, header size) but not decoded; the renderer decodes it.
bool decode_image(const GraphicsCommand& command, const std::string& base64_payload, Image& image,
                  std::string& error);

// Same for data that is already binary (read from a file): `bytes` before the optional zlib step.
bool decode_image_bytes(const GraphicsCommand& command, std::string bytes, Image& image, std::string& error);

}  // namespace witty
