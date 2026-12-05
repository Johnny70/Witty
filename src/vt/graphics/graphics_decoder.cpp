// MODULE: vt/graphics/graphics_decoder
// RESPONSIBILITY: Implementation of decode_image.
// DEPENDS ON: vt/graphics/graphics_decoder.h
// EXPOSES: see graphics_decoder.h
#include "vt/graphics/graphics_decoder.h"

#include <cstdint>
#include <utility>

#include "vt/graphics/base64.h"
#include "vt/graphics/graphics_state.h"
#include "vt/graphics/inflate.h"

namespace witty {

namespace {

constexpr size_t kPngHeaderBytes = 24;

bool side_is_valid(int side) { return side > 0 && side <= kMaxImageSide; }

bool decode_png_header(const std::string& bytes, Image& image, std::string& error) {
    static const char signature[8] = {'\x89', 'P', 'N', 'G', '\r', '\n', '\x1a', '\n'};
    if (bytes.size() < kPngHeaderBytes || bytes.compare(0, 8, signature, 8) != 0 ||
        bytes.compare(12, 4, "IHDR") != 0) {
        error = "EBADPNG:not a PNG file";
        return false;
    }
    auto read_big_endian = [&](size_t offset) {
        std::uint32_t value = 0;
        for (size_t index = 0; index < 4; ++index) {
            value = (value << 8) | static_cast<std::uint8_t>(bytes[offset + index]);
        }
        return value;
    };
    std::uint32_t width = read_big_endian(16);
    std::uint32_t height = read_big_endian(20);
    if (width == 0 || height == 0 || width > static_cast<std::uint32_t>(kMaxImageSide) ||
        height > static_cast<std::uint32_t>(kMaxImageSide) ||
        static_cast<size_t>(width) * height * 4 > kMaxImageBytes) {
        error = "EFBIG:PNG dimensions out of range";
        return false;
    }
    image.width = static_cast<int>(width);
    image.height = static_cast<int>(height);
    image.format = ImageFormat::Png;
    image.data = bytes;
    return true;
}

bool decode_raw_pixels(const GraphicsCommand& command, const std::string& bytes, Image& image,
                       std::string& error) {
    if (!side_is_valid(command.width) || !side_is_valid(command.height)) {
        error = "EINVAL:width (s) and height (v) must be 1.." + std::to_string(kMaxImageSide);
        return false;
    }
    size_t pixels = static_cast<size_t>(command.width) * static_cast<size_t>(command.height);
    size_t bytes_per_pixel = command.format == 24 ? 3 : 4;
    if (pixels * 4 > kMaxImageBytes || bytes.size() != pixels * bytes_per_pixel) {
        error = "EINVAL:payload size does not match width, height and format";
        return false;
    }
    image.width = command.width;
    image.height = command.height;
    image.format = ImageFormat::Rgba;
    if (command.format == 32) {
        image.data = bytes;
        return true;
    }
    image.data.resize(pixels * 4);
    for (size_t pixel = 0; pixel < pixels; ++pixel) {
        image.data[pixel * 4 + 0] = bytes[pixel * 3 + 0];
        image.data[pixel * 4 + 1] = bytes[pixel * 3 + 1];
        image.data[pixel * 4 + 2] = bytes[pixel * 3 + 2];
        image.data[pixel * 4 + 3] = '\xff';
    }
    return true;
}

}  // namespace

bool decode_image(const GraphicsCommand& command, const std::string& base64_payload, Image& image,
                  std::string& error) {
    if (base64_payload.size() > kMaxImageBytes / 3 * 4 + 8) {
        error = "EFBIG:payload too large";
        return false;
    }
    std::string bytes;
    if (!decode_base64(base64_payload, bytes) || bytes.empty()) {
        error = "EINVAL:payload is not valid base64";
        return false;
    }
    return decode_image_bytes(command, std::move(bytes), image, error);
}

bool decode_image_bytes(const GraphicsCommand& command, std::string bytes, Image& image, std::string& error) {
    if (bytes.empty() || bytes.size() > kMaxImageBytes) {
        error = "EINVAL:image data is empty or too large";
        return false;
    }
    if (command.compression == 'z') {
        std::string inflated;
        std::string inflate_error;
        if (!zlib_inflate(bytes, kMaxImageBytes, inflated, inflate_error)) {
            error = "EINVAL:zlib: " + inflate_error;
            return false;
        }
        bytes = std::move(inflated);
    } else if (command.compression != 0) {
        error = "EINVAL:unsupported compression";
        return false;
    }
    if (command.format == 100) {
        return decode_png_header(bytes, image, error);
    }
    if (command.format == 24 || command.format == 32) {
        return decode_raw_pixels(command, bytes, image, error);
    }
    error = "EINVAL:unsupported format (f must be 24, 32 or 100)";
    return false;
}

}  // namespace witty
