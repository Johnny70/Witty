// MODULE: tests/render/png_decoder_test
// RESPONSIBILITY: Test decoding PNG bytes into premultiplied BGRA with WIC and the failure cases.
// DEPENDS ON: render/png_decoder.h, vt/graphics/base64.h
// EXPOSES: main
#include <string>
#include <vector>

#include "check.h"
#include "render/png_decoder.h"
#include "vt/graphics/base64.h"

namespace {

// 2x1 RGBA PNG, red then green, built with Python (struct + zlib.compress).
const char* kPngTwoPixels =
    "iVBORw0KGgoAAAANSUhEUgAAAAIAAAABCAYAAAD0In+KAAAADklEQVR4nGP4z8DwHwQBEPgD/U6VwW8AAAAASUVORK5CYII=";

int test_pixels_come_back_as_bgra() {
    std::string png;
    CHECK(witty::decode_base64(kPngTwoPixels, png));
    std::vector<std::uint8_t> pixels;
    std::string error;
    CHECK(witty::decode_png_to_bgra(png, 2, 1, pixels, error));
    CHECK(pixels.size() == 8);
    CHECK(pixels[0] == 0 && pixels[1] == 0 && pixels[2] == 255 && pixels[3] == 255);  // red
    CHECK(pixels[4] == 0 && pixels[5] == 255 && pixels[6] == 0 && pixels[7] == 255);  // green
    return 0;
}

int test_wrong_size_and_garbage_fail_with_a_message() {
    std::string png;
    CHECK(witty::decode_base64(kPngTwoPixels, png));
    std::vector<std::uint8_t> pixels;
    std::string error;
    CHECK(!witty::decode_png_to_bgra(png, 3, 1, pixels, error) && !error.empty());
    CHECK(!witty::decode_png_to_bgra("not a png at all", 2, 1, pixels, error) && !error.empty());
    CHECK(!witty::decode_png_to_bgra(png.substr(0, 30), 2, 1, pixels, error) && !error.empty());
    return 0;
}

}  // namespace

int main() {
    int failures = test_pixels_come_back_as_bgra() + test_wrong_size_and_garbage_fail_with_a_message();
    return failures == 0 ? 0 : 1;
}
