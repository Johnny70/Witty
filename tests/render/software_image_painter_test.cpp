// MODULE: tests/render/software_image_painter_test
// RESPONSIBILITY: Test PNG decoding (libpng) and drawing terminal images on a PixelCanvas: place, scale, alpha, clip, below/above text.
// DEPENDS ON: render/software_image_painter.h, render/png_decoder.h, render/pixel_canvas.h
// EXPOSES: main
#include <cstdint>
#include <memory>
#include <string>

#include "check.h"
#include "render/png_decoder.h"
#include "render/pixel_canvas.h"
#include "render/software_image_painter.h"

namespace {

// A 2x1 RGBA PNG: opaque red, then blue at half alpha.
const unsigned char kTinyPng[] = {
    0x89, 0x50, 0x4e, 0x47, 0xd,  0xa,  0x1a, 0xa,  0x0,  0x0,  0x0,  0xd,  0x49, 0x48, 0x44, 0x52, 0x0,  0x0,  0x0,
    0x2,  0x0,  0x0,  0x0,  0x1,  0x8,  0x6,  0x0,  0x0,  0x0,  0xf4, 0x22, 0x7f, 0x8a, 0x0,  0x0,  0x0,  0xe,  0x49,
    0x44, 0x41, 0x54, 0x78, 0x9c, 0x63, 0xf8, 0xcf, 0xc0, 0x0,  0x42, 0xd,  0x0,  0xf,  0x7a, 0x3,  0x7e, 0x77, 0xe9,
    0x7f, 0x97, 0x0,  0x0,  0x0,  0x0,  0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82};

std::shared_ptr<const witty::Image> solid_image(unsigned char red, unsigned char green, unsigned char blue) {
    auto image = std::make_shared<witty::Image>();
    image->id = 1;
    image->width = 2;
    image->height = 2;
    image->format = witty::ImageFormat::Rgba;
    for (int pixel = 0; pixel < 4; ++pixel) {
        image->data += std::string{static_cast<char>(red), static_cast<char>(green), static_cast<char>(blue), static_cast<char>(255)};
    }
    return image;
}

witty::VisiblePlacement placement_of(std::shared_ptr<const witty::Image> image, int z_index) {
    witty::VisiblePlacement placement;
    placement.image = std::move(image);
    placement.column = 1;
    placement.row = 1;
    placement.display_width = 8;
    placement.display_height = 8;
    placement.source_width = 2;
    placement.source_height = 2;
    placement.z_index = z_index;
    return placement;
}

int test_png_decodes_to_premultiplied_bgra() {
    std::vector<std::uint8_t> pixels;
    std::string error;
    std::string png(reinterpret_cast<const char*>(kTinyPng), sizeof(kTinyPng));
    CHECK(witty::decode_png_to_bgra(png, 2, 1, pixels, error));
    CHECK(pixels.size() == 8);
    CHECK(pixels[0] == 0 && pixels[2] == 255 && pixels[3] == 255);  // red, opaque
    CHECK(pixels[4] == 128 && pixels[7] == 128);                    // blue at half alpha, premultiplied
    CHECK(!witty::decode_png_to_bgra(png, 3, 1, pixels, error));    // size differs from the header
    CHECK(!witty::decode_png_to_bgra("not a png", 1, 1, pixels, error));
    return 0;
}

int test_image_is_placed_scaled_and_clipped() {
    witty::PixelCanvas canvas;
    canvas.resize(40, 40);
    canvas.fill_rect(0, 0, 40, 40, witty::make_color_f(0, 0, 0, 1));
    witty::VisiblePlacement placement = placement_of(solid_image(255, 0, 0), 0);
    // Cells of 10 x 10 pixels, pane at (5, 5): the image covers x 15..22, y 15..22.
    witty::paint_images_software(canvas, 5.0f, 5.0f, 10.0f, 10.0f, {placement}, false);
    CHECK(canvas.pixel_at(18, 18) == 0xFFFF0000u);
    CHECK(canvas.pixel_at(14, 18) == 0xFF000000u && canvas.pixel_at(23, 18) == 0xFF000000u);
    canvas.fill_rect(0, 0, 40, 40, witty::make_color_f(0, 0, 0, 1));
    canvas.set_clip(0, 0, 18, 40);
    witty::paint_images_software(canvas, 5.0f, 5.0f, 10.0f, 10.0f, {placement}, false);
    CHECK(canvas.pixel_at(16, 18) == 0xFFFF0000u && canvas.pixel_at(19, 18) == 0xFF000000u);
    return 0;
}

int test_below_and_above_text_are_separate() {
    witty::PixelCanvas canvas;
    canvas.resize(40, 40);
    canvas.fill_rect(0, 0, 40, 40, witty::make_color_f(0, 0, 0, 1));
    witty::VisiblePlacement below = placement_of(solid_image(0, 255, 0), -1);
    witty::paint_images_software(canvas, 0.0f, 0.0f, 10.0f, 10.0f, {below}, false);
    CHECK(canvas.pixel_at(14, 14) == 0xFF000000u);  // a below-text image is not drawn in the above pass
    witty::paint_images_software(canvas, 0.0f, 0.0f, 10.0f, 10.0f, {below}, true);
    CHECK(canvas.pixel_at(14, 14) == 0xFF00FF00u);
    return 0;
}

int test_transparent_image_lets_the_background_through() {
    witty::PixelCanvas canvas;
    canvas.resize(40, 40);
    canvas.fill_rect(0, 0, 40, 40, witty::make_color_f(0, 0, 1, 1));
    auto image = std::make_shared<witty::Image>();
    image->width = 2;
    image->height = 2;
    image->format = witty::ImageFormat::Rgba;
    image->data = std::string(16, '\0');  // fully transparent
    witty::paint_images_software(canvas, 0.0f, 0.0f, 10.0f, 10.0f, {placement_of(image, 0)}, false);
    CHECK(canvas.pixel_at(14, 14) == 0xFF0000FFu);
    return 0;
}

}  // namespace

int main() {
    int failures = test_png_decodes_to_premultiplied_bgra() + test_image_is_placed_scaled_and_clipped() +
                   test_below_and_above_text_are_separate() + test_transparent_image_lets_the_background_through();
    return failures == 0 ? 0 : 1;
}
