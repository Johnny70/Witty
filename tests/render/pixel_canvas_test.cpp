// MODULE: tests/render/pixel_canvas_test
// RESPONSIBILITY: Test rectangle fill, clipping and glyph blending of PixelCanvas.
// DEPENDS ON: render/pixel_canvas.h
// EXPOSES: main
#include "check.h"
#include "render/pixel_canvas.h"

namespace {

const witty::ColorF kRed = {1.0f, 0.0f, 0.0f, 1.0f};
const witty::ColorF kWhite = {1.0f, 1.0f, 1.0f, 1.0f};

int test_pack_color_is_opaque_argb() {
    CHECK(witty::pack_color(kRed) == 0xFFFF0000u);
    CHECK(witty::pack_color(witty::ColorF{0.0f, 0.5f, 1.0f, 1.0f}) == 0xFF0080FFu);
    return 0;
}

int test_fill_rect_covers_only_the_rectangle() {
    witty::PixelCanvas canvas;
    canvas.resize(10, 10);
    CHECK(canvas.pixel_at(0, 0) == 0);
    canvas.fill_rect(2.0f, 3.0f, 5.0f, 4.0f, kRed);
    CHECK(canvas.pixel_at(2, 3) == 0xFFFF0000u && canvas.pixel_at(4, 3) == 0xFFFF0000u);
    CHECK(canvas.pixel_at(5, 3) == 0 && canvas.pixel_at(2, 4) == 0 && canvas.pixel_at(1, 3) == 0);
    return 0;
}

int test_fill_rect_outside_the_canvas_is_ignored_and_clip_limits_drawing() {
    witty::PixelCanvas canvas;
    canvas.resize(10, 10);
    canvas.fill_rect(-5.0f, -5.0f, 20.0f, 2.0f, kRed);
    CHECK(canvas.pixel_at(0, 1) == 0xFFFF0000u && canvas.pixel_at(9, 1) == 0xFFFF0000u && canvas.pixel_at(0, 2) == 0);
    canvas.set_clip(4, 4, 6, 6);
    canvas.fill_rect(0.0f, 0.0f, 10.0f, 10.0f, kWhite);
    CHECK(canvas.pixel_at(4, 4) == 0xFFFFFFFFu && canvas.pixel_at(5, 5) == 0xFFFFFFFFu);
    CHECK(canvas.pixel_at(3, 4) == 0 && canvas.pixel_at(6, 5) == 0 && canvas.pixel_at(5, 6) == 0);
    canvas.clear_clip();
    canvas.fill_rect(0.0f, 9.0f, 10.0f, 10.0f, kRed);
    CHECK(canvas.pixel_at(0, 9) == 0xFFFF0000u);
    return 0;
}

int test_glyph_is_blended_by_coverage_at_the_pen_origin() {
    witty::PixelCanvas canvas;
    canvas.resize(10, 10);
    canvas.fill_rect(0.0f, 0.0f, 10.0f, 10.0f, witty::ColorF{0.0f, 0.0f, 0.0f, 1.0f});
    witty::GlyphBitmap glyph;
    glyph.width = 2;
    glyph.height = 1;
    glyph.left = 1;
    glyph.top = 1;  // one pixel above the baseline
    glyph.coverage = {255, 128};
    canvas.blend_glyph(3, 5, glyph, kWhite);  // lands on y = 4, x = 4 and 5
    CHECK(canvas.pixel_at(4, 4) == 0xFFFFFFFFu);
    CHECK(canvas.pixel_at(5, 4) == 0xFF808080u);
    CHECK(canvas.pixel_at(3, 4) == 0xFF000000u && canvas.pixel_at(6, 4) == 0xFF000000u);
    return 0;
}

int test_resize_clears_and_pixel_at_outside_is_zero() {
    witty::PixelCanvas canvas;
    canvas.resize(4, 4);
    canvas.fill_rect(0.0f, 0.0f, 4.0f, 4.0f, kRed);
    canvas.resize(0, -3);
    CHECK(canvas.width() == 1 && canvas.height() == 1 && canvas.pixel_at(0, 0) == 0);
    CHECK(canvas.pixel_at(-1, 0) == 0 && canvas.pixel_at(1, 0) == 0);
    return 0;
}

}  // namespace

int main() {
    int failures = test_pack_color_is_opaque_argb() + test_fill_rect_covers_only_the_rectangle() +
                   test_fill_rect_outside_the_canvas_is_ignored_and_clip_limits_drawing() +
                   test_glyph_is_blended_by_coverage_at_the_pen_origin() + test_resize_clears_and_pixel_at_outside_is_zero();
    return failures == 0 ? 0 : 1;
}
