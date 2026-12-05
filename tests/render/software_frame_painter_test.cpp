// MODULE: tests/render/software_frame_painter_test
// RESPONSIBILITY: Test the CPU screen effects (retro, crt, rain, crawl) through paint_frame_software with a fake font.
// DEPENDS ON: render/software_frame_painter.h, render/software_scene_painter.h, vt/parser.h, vt/screen.h
// EXPOSES: main
#include <cstdint>
#include <string>
#include <vector>

#include "check.h"
#include "render/software_frame_painter.h"
#include "render/software_scene_painter.h"
#include "vt/parser.h"
#include "vt/screen.h"

namespace {

constexpr int kWidth = 100;
constexpr int kHeight = 80;

// Every character is a solid 6x10 square on the baseline (row 12 of a 8x16 cell); the space has no glyph.
class SquareFont final : public witty::GlyphSource {
public:
    SquareFont() {
        square_.width = 6;
        square_.height = 10;
        square_.left = 1;
        square_.top = 10;
        square_.coverage.assign(60, 255);
    }
    float cell_width() const override { return 8.0f; }
    float cell_height() const override { return 16.0f; }
    int baseline() const override { return 12; }
    const witty::GlyphBitmap& glyph(char32_t codepoint, bool) override { return codepoint == U' ' ? empty_ : square_; }

private:
    witty::GlyphBitmap square_;
    witty::GlyphBitmap empty_;
};

struct Fixture {
    Fixture() : screen(10, 3, 10) {
        witty::Parser parser(screen, [](const std::string&) {});
        parser.feed("A");
        canvas.resize(kWidth, kHeight);
        witty::PaneView pane;
        pane.frame.screen = &screen;
        pane.x = 10.0f;
        pane.y = 20.0f;
        pane.width = 80.0f;
        pane.height = 48.0f;
        pane.focused = true;
        scene.panes.push_back(pane);
        scene.window_width = static_cast<float>(kWidth);
    }
    void paint() { witty::paint_frame_software(canvas, scratch, font, scene); }
    witty::Screen screen;
    witty::PixelCanvas canvas;
    witty::PixelCanvas scratch;
    SquareFont font;
    witty::SceneView scene;
};

std::vector<std::uint32_t> pixels_of(const witty::PixelCanvas& canvas) {
    return std::vector<std::uint32_t>(canvas.pixels(), canvas.pixels() + canvas.width() * canvas.height());
}

std::uint32_t brightness(std::uint32_t pixel) { return ((pixel >> 16) & 0xFF) + ((pixel >> 8) & 0xFF) + (pixel & 0xFF); }

int test_no_effect_is_the_flat_scene() {
    Fixture fixture;
    fixture.paint();
    witty::PixelCanvas flat;
    flat.resize(kWidth, kHeight);
    witty::paint_scene_software(flat, fixture.font, fixture.scene);
    CHECK(pixels_of(fixture.canvas) == pixels_of(flat));
    return 0;
}

int test_crt_has_scanlines_and_dark_corners_and_does_not_move() {
    Fixture fixture;
    fixture.scene.theme.effect = witty::ScreenEffect::Crt;
    fixture.scene.theme.effect_strength = 100;
    fixture.paint();
    CHECK(brightness(fixture.canvas.pixel_at(50, 40)) <= brightness(fixture.canvas.pixel_at(50, 39)));  // scanline row
    CHECK(brightness(fixture.canvas.pixel_at(0, 0)) <= brightness(fixture.canvas.pixel_at(50, 39)));    // dark corner
    std::vector<std::uint32_t> first = pixels_of(fixture.canvas);
    fixture.scene.effect_time_ms = 123456;
    fixture.paint();
    CHECK(pixels_of(fixture.canvas) == first);  // the calm look ignores the clock
    return 0;
}

int test_retro_is_deterministic_and_glows() {
    Fixture fixture;
    fixture.scene.theme.effect = witty::ScreenEffect::Retro;
    fixture.scene.effect_time_ms = 4000;
    fixture.paint();
    std::vector<std::uint32_t> first = pixels_of(fixture.canvas);
    fixture.paint();
    CHECK(pixels_of(fixture.canvas) == first);
    Fixture flat_fixture;
    flat_fixture.paint();
    // Glow: the cell next to the letter (x 17, still empty in the flat picture) is lit by the blur.
    CHECK(brightness(fixture.canvas.pixel_at(17, 30)) > 0);
    return 0;
}

int test_rain_dims_the_picture_and_draws_green() {
    Fixture fixture;
    fixture.scene.screensaver_running = true;
    fixture.scene.effect_time_ms = 5000;
    fixture.paint();
    Fixture flat_fixture;
    flat_fixture.paint();
    bool found_rain = false;
    for (int y = 0; y < kHeight && !found_rain; ++y) {
        for (int x = 0; x < kWidth; ++x) {
            std::uint32_t pixel = fixture.canvas.pixel_at(x, y);
            if (((pixel >> 8) & 0xFF) > 150 && (pixel & 0xFF) < 255) {
                found_rain = true;
                break;
            }
        }
    }
    CHECK(found_rain);
    CHECK(brightness(fixture.canvas.pixel_at(95, 78)) <= brightness(flat_fixture.canvas.pixel_at(95, 78)));
    return 0;
}

int test_crawl_keeps_the_cursor_line_at_the_bottom() {
    Fixture fixture;
    fixture.scene.theme.effect = witty::ScreenEffect::Crawl;
    fixture.paint();
    std::uint32_t foreground = 0xFF000000u | (static_cast<std::uint32_t>(fixture.scene.theme.foreground.red) << 16) |
                               (static_cast<std::uint32_t>(fixture.scene.theme.foreground.green) << 8) |
                               fixture.scene.theme.foreground.blue;
    CHECK(fixture.canvas.pixel_at(13, 70) == foreground);  // the typing line is in front, near full size
    std::vector<std::uint32_t> first = pixels_of(fixture.canvas);
    fixture.paint();
    CHECK(pixels_of(fixture.canvas) == first);
    return 0;
}

}  // namespace

int main() {
    return test_no_effect_is_the_flat_scene() + test_crt_has_scanlines_and_dark_corners_and_does_not_move() +
                   test_retro_is_deterministic_and_glows() + test_rain_dims_the_picture_and_draws_green() +
                   test_crawl_keeps_the_cursor_line_at_the_bottom() ==
               0
               ? 0
               : 1;
}
