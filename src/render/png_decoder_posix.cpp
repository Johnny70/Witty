// MODULE: render/png_decoder_posix
// RESPONSIBILITY: decode_png_to_bgra for Linux with libpng (simplified API): premultiplied BGRA pixels.
// DEPENDS ON: render/png_decoder.h, libpng
// EXPOSES: see png_decoder.h
#include "render/png_decoder.h"

#include <png.h>

#include <cstring>

namespace witty {

bool decode_png_to_bgra(const std::string& png_bytes, int width, int height, std::vector<std::uint8_t>& pixels,
                        std::string& error) {
    png_image image;
    std::memset(&image, 0, sizeof(image));
    image.version = PNG_IMAGE_VERSION;
    if (png_image_begin_read_from_memory(&image, png_bytes.data(), png_bytes.size()) == 0) {
        error = std::string("not a decodable PNG: ") + image.message;
        png_image_free(&image);
        return false;
    }
    if (static_cast<int>(image.width) != width || static_cast<int>(image.height) != height) {
        error = "the PNG size differs from its header";
        png_image_free(&image);
        return false;
    }
    image.format = PNG_FORMAT_BGRA;  // straight alpha, 8 bits per channel
    pixels.assign(PNG_IMAGE_SIZE(image), 0);
    if (png_image_finish_read(&image, nullptr, pixels.data(), 0, nullptr) == 0) {
        error = std::string("the PNG could not be read: ") + image.message;
        png_image_free(&image);
        return false;
    }
    png_image_free(&image);
    for (size_t offset = 0; offset + 3 < pixels.size(); offset += 4) {
        unsigned alpha = pixels[offset + 3];
        for (size_t channel = 0; channel < 3; ++channel) {
            pixels[offset + channel] = static_cast<std::uint8_t>((pixels[offset + channel] * alpha + 127) / 255);
        }
    }
    return true;
}

}  // namespace witty
