// MODULE: tests/render/d3d_renderer_test
// RESPONSIBILITY: Draw a frame on a hidden window and check pixels of the back buffer.
// DEPENDS ON: render/renderer.h, window/win32_window.h
// EXPOSES: main
#include <cstdint>
#include <memory>

#include "check.h"
#include "render/crawl_geometry.h"
#include "render/renderer.h"
#include "vt/graphics/visible_placements.h"
#include "vt/parser.h"
#include "window/win32_window.h"

namespace {

constexpr std::uint32_t kRgbMask = 0x00FFFFFF;
constexpr std::uint32_t kWindowBackground = 0x000C0C0C;
constexpr std::uint32_t kDefaultForeground = 0x00CCCCCC;
constexpr std::uint32_t kRed = 0x00FF0000;

bool pixel_in_cell(witty::Renderer& renderer, int column, int row, std::uint32_t& rgb) {
    int x = static_cast<int>(renderer.cell_width() * static_cast<float>(column)) + 1;
    int y = static_cast<int>(renderer.cell_height() * static_cast<float>(row)) + 1;
    std::uint32_t bgra = 0;
    if (!renderer.read_pixel(x, y, bgra)) {
        return false;
    }
    rgb = bgra & kRgbMask;
    return true;
}

witty::SceneView single_pane_scene(const witty::Screen& screen, const witty::Selection* selection,
                                   int width, int height) {
    witty::PaneView pane;
    pane.frame.screen = &screen;
    pane.frame.selection = selection;
    pane.width = static_cast<float>(width);
    pane.height = static_cast<float>(height);
    witty::SceneView scene;
    scene.panes.push_back(pane);
    scene.window_width = static_cast<float>(width);
    return scene;
}

int test_background_cursor_and_selection_are_drawn() {
    witty::Win32Window window;
    CHECK(window.create("renderer test", 500, 300, witty::WindowHandlers{}));
    int width = 0;
    int height = 0;
    window.client_size(width, height);
    std::unique_ptr<witty::Renderer> renderer_owner = witty::create_renderer(window.handle(), width, height, 18.0f, "");
    witty::Renderer& renderer = *renderer_owner;

    witty::Screen screen(10, 3);
    witty::Style red_background;
    red_background.background.is_default = false;
    red_background.background.red = 255;
    screen.set_style(red_background);
    screen.put_codepoint(U' ');
    screen.set_style(witty::Style{});

    witty::Selection selection;
    selection.start({0, 3});
    selection.extend({0, 4});

    witty::SceneView scene = single_pane_scene(screen, &selection, width, height);
    CHECK(renderer.draw(scene));

    std::uint32_t rgb = 0;
    CHECK(pixel_in_cell(renderer, 0, 0, rgb) && rgb == kRed);
    CHECK(pixel_in_cell(renderer, 1, 0, rgb) && rgb == kDefaultForeground);  // cursor
    CHECK(pixel_in_cell(renderer, 3, 0, rgb) && rgb == kDefaultForeground);  // selection
    CHECK(pixel_in_cell(renderer, 6, 0, rgb) && rgb == kWindowBackground);
    CHECK(pixel_in_cell(renderer, 6, 2, rgb) && rgb == kWindowBackground);
    return 0;
}

int test_two_panes_and_tab_bar_are_drawn_at_their_positions() {
    witty::Win32Window window;
    CHECK(window.create("renderer test", 500, 300, witty::WindowHandlers{}));
    std::unique_ptr<witty::Renderer> renderer_owner = witty::create_renderer(window.handle(), 400, 300, 18.0f, "");
    witty::Renderer& renderer = *renderer_owner;
    witty::Screen left(5, 2);
    witty::Screen right(5, 2);
    witty::Style red_background;
    red_background.background.is_default = false;
    red_background.background.red = 255;
    right.set_style(red_background);
    right.put_codepoint(U' ');
    right.set_style(witty::Style{});

    witty::SceneView scene;
    witty::PaneView left_pane;
    left_pane.frame.screen = &left;
    left_pane.y = 40.0f;
    left_pane.width = 190.0f;
    left_pane.height = 100.0f;
    witty::PaneView right_pane = left_pane;
    right_pane.frame.screen = &right;
    right_pane.x = 200.0f;
    scene.panes = {left_pane, right_pane};
    scene.tab_labels = {L"one", L"two"};
    scene.tab_bar_height = 30.0f;
    scene.window_width = 400.0f;
    CHECK(renderer.draw(scene));

    std::uint32_t bgra = 0;
    CHECK(renderer.read_pixel(202, 42, bgra) && (bgra & kRgbMask) == kRed);   // right pane cell 0
    CHECK(renderer.read_pixel(5, 42, bgra) && (bgra & kRgbMask) != kRed);     // left pane
    CHECK(renderer.read_pixel(390, 5, bgra) && (bgra & kRgbMask) == 0x001B1B1B);  // bar background: the default theme mixes 8% text color into the background
    CHECK(renderer.read_pixel(190, 160, bgra) && (bgra & kRgbMask) == kWindowBackground);
    return 0;
}

int test_kitty_image_is_drawn_over_the_cells() {
    witty::Win32Window window;
    CHECK(window.create("renderer test", 500, 300, witty::WindowHandlers{}));
    std::unique_ptr<witty::Renderer> renderer_owner = witty::create_renderer(window.handle(), 400, 300, 18.0f, "");
    witty::Renderer& renderer = *renderer_owner;
    witty::Screen screen(10, 4);
    witty::Parser parser(screen, [](const std::string&) {});
    // 1x1 opaque blue RGBA pixel stretched over 2 columns x 2 rows, cursor stays in place (C=1).
    parser.feed("_Ga=T,f=32,s=1,v=1,i=1,c=2,r=2,C=1,q=1;AAD//w==");
    parser.feed("\\");
    screen.set_cell_pixel_size(static_cast<int>(renderer.cell_width()), static_cast<int>(renderer.cell_height()));

    witty::PaneView pane;
    pane.frame.screen = &screen;
    pane.width = 400.0f;
    pane.height = 300.0f;
    pane.placements = witty::visible_placements(screen, 0);
    CHECK(pane.placements.size() == 1);
    witty::SceneView scene;
    scene.panes.push_back(pane);
    scene.window_width = 400.0f;
    CHECK(renderer.draw(scene));

    std::uint32_t rgb = 0;
    CHECK(pixel_in_cell(renderer, 1, 1, rgb) && rgb == 0x000000FF);  // inside the image
    CHECK(pixel_in_cell(renderer, 4, 1, rgb) && rgb == kWindowBackground);  // outside it
    return 0;
}

int test_cell_counts_follow_window_size() {
    witty::Win32Window window;
    CHECK(window.create("renderer test", 500, 300, witty::WindowHandlers{}));
    std::unique_ptr<witty::Renderer> renderer_owner = witty::create_renderer(window.handle(), 400, 300, 18.0f, "");
    witty::Renderer& renderer = *renderer_owner;
    CHECK(renderer.columns_for_width(0) == 1);
    CHECK(renderer.rows_for_height(0) == 1);
    CHECK(renderer.columns_for_width(400) > 20);
    CHECK(renderer.rows_for_height(300) > 5);
    return 0;
}

int test_resize_and_paint_keep_working() {
    witty::Win32Window window;
    CHECK(window.create("renderer test", 500, 300, witty::WindowHandlers{}));
    std::unique_ptr<witty::Renderer> renderer_owner = witty::create_renderer(window.handle(), 400, 300, 18.0f, "");
    witty::Renderer& renderer = *renderer_owner;
    witty::Screen screen(10, 3);
    witty::SceneView scene = single_pane_scene(screen, nullptr, 300, 200);
    renderer.resize(300, 200);
    CHECK(renderer.paint(scene));
    return 0;
}

int test_crawl_theme_tilts_the_panes_and_keeps_the_sky_above() {
    witty::Win32Window window;
    CHECK(window.create("renderer test", 500, 300, witty::WindowHandlers{}));
    std::unique_ptr<witty::Renderer> renderer_owner = witty::create_renderer(window.handle(), 400, 300, 18.0f, "");
    witty::Renderer& renderer = *renderer_owner;
    witty::Screen screen(10, 1);
    witty::Style red_background;
    red_background.background.is_default = false;
    red_background.background.red = 255;
    screen.set_style(red_background);
    screen.put_codepoint(U' ');
    screen.set_style(witty::Style{});

    witty::PaneView pane;
    pane.frame.screen = &screen;
    pane.y = 250.0f;
    pane.width = 400.0f;
    pane.height = 50.0f;
    witty::SceneView scene;
    scene.panes.push_back(pane);
    scene.window_width = 400.0f;
    scene.theme.effect = witty::ScreenEffect::Crawl;
    CHECK(renderer.draw(scene));

    // The cursor line is moved down to the bottom edge, so the red cell sits that much lower.
    float shift = 300.0f - (250.0f + renderer.cell_height());
    witty::CrawlPoint red_cell = witty::crawl_map_point(4.0f, 256.0f + shift, 400.0f, 300.0f, witty::kNormalCrawlTilt);
    std::uint32_t bgra = 0;
    CHECK(renderer.read_pixel(static_cast<int>(red_cell.x), static_cast<int>(red_cell.y), bgra));
    CHECK((bgra & kRgbMask) == kRed);
    CHECK(renderer.read_pixel(390, 100, bgra) && (bgra & kRgbMask) != kRed);
    return 0;
}

int test_retro_theme_draws_and_flickers_over_time() {
    witty::Win32Window window;
    CHECK(window.create("renderer test", 500, 300, witty::WindowHandlers{}));
    std::unique_ptr<witty::Renderer> renderer_owner = witty::create_renderer(window.handle(), 400, 300, 18.0f, "");
    witty::Renderer& renderer = *renderer_owner;
    witty::Screen screen(10, 3);
    witty::SceneView scene = single_pane_scene(screen, nullptr, 400, 300);
    scene.theme.effect = witty::ScreenEffect::Retro;
    scene.theme.background = {40, 40, 40};
    std::uint32_t first_pixels[2] = {0, 0};
    std::uint64_t times[2] = {0, 1010};
    for (int index = 0; index < 2; ++index) {
        scene.effect_time_ms = times[index];
        CHECK(renderer.draw(scene));
        CHECK(renderer.read_pixel(200, 150, first_pixels[index]));
    }
    CHECK(first_pixels[0] != first_pixels[1]);  // the flicker changed the brightness
    return 0;
}

int test_screensaver_dims_the_scene_and_draws_green_rain() {
    witty::Win32Window window;
    CHECK(window.create("renderer test", 500, 300, witty::WindowHandlers{}));
    std::unique_ptr<witty::Renderer> renderer_owner = witty::create_renderer(window.handle(), 400, 300, 18.0f, "");
    witty::Renderer& renderer = *renderer_owner;
    witty::Screen screen(10, 3);
    witty::SceneView scene = single_pane_scene(screen, nullptr, 400, 300);
    scene.theme.background = {200, 200, 200};
    scene.screensaver_running = true;
    scene.effect_time_ms = 5000;
    CHECK(renderer.draw(scene));
    int dark_samples = 0;
    int green_samples = 0;
    for (int y = 0; y < 300; y += 3) {
        for (int x = 0; x < 400; x += 3) {
            std::uint32_t bgra = 0;
            CHECK(renderer.read_pixel(x, y, bgra));
            int red = static_cast<int>((bgra >> 16) & 0xFF);
            int green = static_cast<int>((bgra >> 8) & 0xFF);
            dark_samples += red < 60 && green < 60 ? 1 : 0;
            green_samples += green > red + 60 ? 1 : 0;
        }
    }
    CHECK(dark_samples > 5000);  // the light background is hidden
    CHECK(green_samples > 20);   // the rain is there
    return 0;
}

int test_border_surrounds_the_screen_and_crt_look_keeps_drawing() {
    witty::Win32Window window;
    CHECK(window.create("renderer test", 500, 300, witty::WindowHandlers{}));
    std::unique_ptr<witty::Renderer> renderer_owner = witty::create_renderer(window.handle(), 400, 300, 18.0f, "");
    witty::Renderer& renderer = *renderer_owner;
    witty::Screen screen(10, 3);
    witty::SceneView scene = single_pane_scene(screen, nullptr, 400, 300);
    scene.panes[0].x = 40.0f;
    scene.panes[0].y = 40.0f;
    scene.panes[0].width = 320.0f;
    scene.panes[0].height = 220.0f;
    scene.theme.background = {0, 0, 200};
    scene.theme.border = {200, 0, 0};
    scene.theme.border_share = 0.1f;
    std::uint32_t corner = 0;
    std::uint32_t inside = 0;
    CHECK(renderer.draw(scene));
    CHECK(renderer.read_pixel(5, 5, corner) && renderer.read_pixel(300, 200, inside));
    CHECK((corner & kRgbMask) == 0xC80000);
    CHECK((inside & kRgbMask) == 0x0000C8);
    scene.theme.effect = witty::ScreenEffect::Crt;
    CHECK(renderer.draw(scene));
    CHECK(renderer.read_pixel(200, 150, inside));
    CHECK((inside & 0x0000FF) > 100);  // still the blue screen, a little darker from scanlines
    return 0;
}

}  // namespace

int main() {
    int failures = test_background_cursor_and_selection_are_drawn() +
                   test_two_panes_and_tab_bar_are_drawn_at_their_positions() +
                   test_kitty_image_is_drawn_over_the_cells() + test_cell_counts_follow_window_size() +
                   test_resize_and_paint_keep_working() +
                   test_crawl_theme_tilts_the_panes_and_keeps_the_sky_above() +
                   test_retro_theme_draws_and_flickers_over_time() +
                   test_screensaver_dims_the_scene_and_draws_green_rain() +
                   test_border_surrounds_the_screen_and_crt_look_keeps_drawing();
    return failures == 0 ? 0 : 1;
}
