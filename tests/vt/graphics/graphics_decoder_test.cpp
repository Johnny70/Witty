// MODULE: tests/vt/graphics/graphics_decoder_test
// RESPONSIBILITY: Test turning payloads (RGB, RGBA, zlib, PNG header) into images and the errors.
// DEPENDS ON: vt/graphics/graphics_decoder.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "vt/graphics/graphics_decoder.h"

namespace {

// 2x1 pixels red, green: RGBA, RGB and zlib.compress of the RGBA bytes (Python).
const char* kRgbaTwoPixels = "/wAA/wD/AP8=";
const char* kRgbTwoPixels = "/wAAAP8A";
const char* kZlibTwoPixels = "eJz7z8DwHwQBEPcD/Q==";
// 2x1 PNG built with Python (struct + zlib.compress).
const char* kPngTwoPixels =
    "iVBORw0KGgoAAAANSUhEUgAAAAIAAAABCAYAAAD0In+KAAAADklEQVR4nGP4z8DwHwQBEPgD/U6VwW8AAAAASUVORK5CYII=";

witty::GraphicsCommand command_for(int format, int width, int height) {
    witty::GraphicsCommand command;
    command.format = format;
    command.width = width;
    command.height = height;
    return command;
}

int test_rgba_and_rgb() {
    witty::Image image;
    std::string error;
    CHECK(witty::decode_image(command_for(32, 2, 1), kRgbaTwoPixels, image, error));
    CHECK(image.width == 2 && image.height == 1 && image.format == witty::ImageFormat::Rgba);
    CHECK(image.data.size() == 8 && image.data[0] == '\xff' && image.data[7] == '\xff');
    CHECK(witty::decode_image(command_for(24, 2, 1), kRgbTwoPixels, image, error));
    CHECK(image.data.size() == 8 && image.data[3] == '\xff' && image.data[4] == '\0' && image.data[7] == '\xff');
    return 0;
}

int test_zlib_compressed_pixels() {
    witty::GraphicsCommand command = command_for(32, 2, 1);
    command.compression = 'z';
    witty::Image image;
    std::string error;
    CHECK(witty::decode_image(command, kZlibTwoPixels, image, error));
    CHECK(image.data.size() == 8 && image.data[0] == '\xff');
    CHECK(!witty::decode_image(command, kRgbaTwoPixels, image, error));  // not zlib data
    return 0;
}

int test_png_header_is_read() {
    witty::Image image;
    std::string error;
    CHECK(witty::decode_image(command_for(100, 0, 0), kPngTwoPixels, image, error));
    CHECK(image.format == witty::ImageFormat::Png && image.width == 2 && image.height == 1);
    CHECK(!witty::decode_image(command_for(100, 0, 0), kRgbaTwoPixels, image, error));
    CHECK(error.find("EBADPNG") == 0);
    return 0;
}

int test_bad_input_is_rejected_with_a_code() {
    witty::Image image;
    std::string error;
    CHECK(!witty::decode_image(command_for(32, 0, 1), kRgbaTwoPixels, image, error) && error.find("EINVAL") == 0);
    CHECK(!witty::decode_image(command_for(32, 3, 1), kRgbaTwoPixels, image, error) && error.find("EINVAL") == 0);
    CHECK(!witty::decode_image(command_for(32, 2, 1), "***", image, error) && !error.empty());
    CHECK(!witty::decode_image(command_for(77, 2, 1), kRgbaTwoPixels, image, error) && !error.empty());
    CHECK(!witty::decode_image(command_for(32, 10001, 1), kRgbaTwoPixels, image, error));
    return 0;
}

}  // namespace

int main() {
    int failures = test_rgba_and_rgb() + test_zlib_compressed_pixels() + test_png_header_is_read() +
                   test_bad_input_is_rejected_with_a_code();
    return failures == 0 ? 0 : 1;
}
