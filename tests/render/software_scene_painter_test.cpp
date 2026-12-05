// MODULE: tests/render/software_scene_painter_test
// RESPONSIBILITY: Test that a scene is painted with the right colors, glyphs, cursor, decorations and tab bar,
//                 using a fake font whose glyphs are solid squares.
// DEPENDS ON: render/software_scene_painter.h, vt/parser.h, vt/screen.h
// EXPOSES: main
#include <string>

#include "check.h"
#include "render/software_scene_painter.h"
#include "layout/tab_bar_geometry.h"
#include "theme/tab_bar_colors.h"
#include "vt/parser.h"
#include "vt/screen.h"

namespace {

constexpr int kCellWidth = 8;
constexpr int kCellHeight = 16;

// Every character is a solid 6x10 square sitting on the baseline (row 12 of the cell); the space has no glyph.
class SquareFont final : public witty::GlyphSource {
public:
    SquareFont() {
        square_.width = 6;
        square_.height = 10;
        square_.left = 1;
        square_.top = 10;
        square_.coverage.assign(60, 255);
    }
    float cell_width() const override { return kCellWidth; }
    float cell_height() const override { return kCellHeight; }
    int baseline() const override { return 12; }
    const witty::GlyphBitmap& glyph(char32_t codepoint, bool) override { return codepoint == U' ' ? empty_ : square_; }

private:
    witty::GlyphBitmap square_;
    witty::GlyphBitmap empty_;
};

struct Fixture {
    explicit Fixture(const std::string& output) : screen(10, 3, 10) {
        witty::Parser parser(screen, [](const std::string&) {});
        parser.feed(output);
        canvas.resize(100, 80);
        witty::PaneView pane;
        pane.frame.screen = &screen;
        pane.x = 10.0f;
        pane.y = 20.0f;
        pane.width = 80.0f;
        pane.height = 48.0f;
        pane.focused = true;
        scene.panes.push_back(pane);
        scene.window_width = 100.0f;
    }
    void paint() { witty::paint_scene_software(canvas, font, scene); }
    witty::Screen screen;
    witty::PixelCanvas canvas;
    SquareFont font;
    witty::SceneView scene;
};

std::uint32_t rgb(const witty::Rgb& color) {
    return 0xFF000000u | (static_cast<std::uint32_t>(color.red) << 16) | (static_cast<std::uint32_t>(color.green) << 8) |
           color.blue;
}

int test_background_text_and_empty_cells() {
    Fixture fixture("A B");
    fixture.paint();
    const witty::Theme& theme = fixture.scene.theme;
    CHECK(fixture.canvas.pixel_at(2, 2) == rgb(theme.background));  // window outside the pane
    // The glyph square of cell (0,0): x 11..16, y from 20+12-10 = 22 to 31.
    CHECK(fixture.canvas.pixel_at(11, 22) == rgb(theme.foreground) && fixture.canvas.pixel_at(16, 31) == rgb(theme.foreground));
    CHECK(fixture.canvas.pixel_at(10, 22) == rgb(theme.background) && fixture.canvas.pixel_at(17, 22) == rgb(theme.background));
    CHECK(fixture.canvas.pixel_at(11 + kCellWidth, 22) == rgb(theme.background));  // the space shows no glyph
    CHECK(fixture.canvas.pixel_at(11 + 2 * kCellWidth, 22) == rgb(theme.foreground));
    return 0;
}

int test_cell_background_color_is_drawn_and_underline_is_in_the_cell_bottom() {
    Fixture fixture("\x1b[44m \x1b[0m\x1b[4mx");
    fixture.paint();
    const witty::Theme& theme = fixture.scene.theme;
    std::uint32_t blue = rgb(theme.ansi[4]);
    CHECK(fixture.canvas.pixel_at(10, 20) == blue && fixture.canvas.pixel_at(17, 35) == blue);
    CHECK(fixture.canvas.pixel_at(18, 20) != blue);
    // Underline of cell 1: one pixel line, 1 pixel above the bottom of the cell (y = 20 + 16 - 2).
    CHECK(fixture.canvas.pixel_at(19, 34) == rgb(theme.foreground));
    return 0;
}

int test_block_cursor_inverts_its_cell_and_bar_cursor_is_two_pixels() {
    Fixture block("");
    block.paint();
    const witty::Theme& theme = block.scene.theme;
    CHECK(block.canvas.pixel_at(10, 20) == rgb(theme.foreground));  // inverted cell at the cursor
    Fixture bar("\x1b[6 q");
    bar.paint();
    CHECK(bar.canvas.pixel_at(10, 20) == rgb(theme.foreground) && bar.canvas.pixel_at(11, 20) == rgb(theme.foreground));
    CHECK(bar.canvas.pixel_at(12, 20) == rgb(theme.background));
    return 0;
}

int test_tab_bar_and_focus_border() {
    Fixture fixture("");
    fixture.canvas.resize(400, 80);
    fixture.scene.window_width = 400.0f;
    fixture.scene.tab_bar_height = 20.0f;
    fixture.scene.tab_labels = {L"one", L"two"};
    fixture.scene.active_tab = 0;
    fixture.scene.mark_focused_pane = true;
    fixture.paint();
    witty::TabBarColors colors = witty::tab_bar_colors(fixture.scene.theme);
    int tab_width = static_cast<int>(witty::tab_width_pixels(static_cast<float>(kCellWidth)));
    CHECK(fixture.canvas.pixel_at(0, 19) == rgb(colors.active_tab));
    CHECK(fixture.canvas.pixel_at(tab_width - 1, 19) == rgb(colors.bar));  // the gap between two tabs
    CHECK(fixture.canvas.pixel_at(tab_width, 19) == rgb(colors.inactive_tab));
    // Focus border: 2 pixels outside the pane's left edge.
    CHECK(fixture.canvas.pixel_at(8, 40) == 0xFF4D8CD9u);
    return 0;
}

}  // namespace

int main() {
    int failures = test_background_text_and_empty_cells() +
                   test_cell_background_color_is_drawn_and_underline_is_in_the_cell_bottom() +
                   test_block_cursor_inverts_its_cell_and_bar_cursor_is_two_pixels() + test_tab_bar_and_focus_border();
    return failures == 0 ? 0 : 1;
}
