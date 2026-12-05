// MODULE: tests/render/software_renderer_test
// RESPONSIBILITY: Test SoftwareRenderer with the system's default monospace font and no window.
// DEPENDS ON: render/software_renderer.h, vt/parser.h
// EXPOSES: main
#include <cstdint>
#include <string>

#include "check.h"
#include "render/software_renderer.h"
#include "vt/parser.h"
#include "vt/screen.h"

namespace {

constexpr int kWindowWidth = 320;
constexpr int kWindowHeight = 160;
constexpr float kFontSize = 16.0f;

int test_cell_metrics_and_grid_size() {
    witty::SoftwareRenderer renderer(nullptr, kWindowWidth, kWindowHeight, kFontSize, "");
    CHECK(renderer.cell_width() >= 4.0f && renderer.cell_height() > renderer.cell_width());
    CHECK(renderer.columns_for_width(kWindowWidth) == static_cast<int>(kWindowWidth / renderer.cell_width()));
    CHECK(renderer.columns_for_width(0) == 1 && renderer.rows_for_height(0) == 1);
    float before = renderer.cell_width();
    CHECK(renderer.set_font_size(32.0f) && renderer.cell_width() > before);
    CHECK(!renderer.set_font_size(0.0f));  // refused, the old font stays
    return 0;
}

int test_text_is_drawn_in_its_cell_and_nowhere_else() {
    witty::SoftwareRenderer renderer(nullptr, kWindowWidth, kWindowHeight, kFontSize, "");
    witty::Screen screen(10, 3, 10);
    witty::Parser parser(screen, [](const std::string&) {});
    parser.feed("W");
    witty::SceneView scene;
    witty::PaneView pane;
    pane.frame.screen = &screen;
    pane.width = static_cast<float>(kWindowWidth);
    pane.height = static_cast<float>(kWindowHeight);
    scene.panes.push_back(pane);
    scene.window_width = static_cast<float>(kWindowWidth);
    CHECK(renderer.paint(scene));
    std::uint32_t background = 0;
    CHECK(renderer.read_pixel(kWindowWidth - 1, kWindowHeight - 1, background));
    CHECK(background == 0xFF0C0C0Cu);  // the default theme background
    int lit_pixels = 0;
    for (int y = 0; y < static_cast<int>(renderer.cell_height()); ++y) {
        for (int x = 0; x < static_cast<int>(renderer.cell_width()); ++x) {
            std::uint32_t pixel = 0;
            CHECK(renderer.read_pixel(x, y, pixel));
            lit_pixels += pixel != background ? 1 : 0;
        }
    }
    CHECK(lit_pixels > 10);  // a W has many pixels
    std::uint32_t next_cell = 0;
    CHECK(renderer.read_pixel(static_cast<int>(renderer.cell_width() * 2.0f) + 1, 2, next_cell) && next_cell == background);
    std::uint32_t outside = 0;
    CHECK(!renderer.read_pixel(-1, 0, outside) && !renderer.read_pixel(kWindowWidth, 0, outside));
    return 0;
}

int test_unknown_font_family_falls_back_to_a_usable_font() {
    witty::SoftwareRenderer renderer(nullptr, kWindowWidth, kWindowHeight, kFontSize, "No Such Font Family 12345");
    CHECK(renderer.cell_width() >= 1.0f);
    return 0;
}

}  // namespace

int main() {
    int failures = test_cell_metrics_and_grid_size() + test_text_is_drawn_in_its_cell_and_nowhere_else() +
                   test_unknown_font_family_falls_back_to_a_usable_font();
    return failures == 0 ? 0 : 1;
}
