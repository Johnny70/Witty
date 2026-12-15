// MODULE: tests/render/gl_renderer_test
// RESPONSIBILITY: Draw the same scenes with the GlRenderer and the SoftwareRenderer and compare the pictures. Skipped when no OpenGL 3.3 window can be had.
// DEPENDS ON: render/gl_renderer.h, render/software_renderer.h, theme/builtin_themes.h, vt/parser.h
// EXPOSES: main
#include <SDL.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include "check.h"
#include "render/gl_renderer.h"
#include "render/software_renderer.h"
#include "theme/builtin_themes.h"
#include "vt/parser.h"
#include "vt/screen.h"

namespace {

constexpr int kWidth = 640;
constexpr int kHeight = 320;
constexpr float kFontSize = 18.0f;

struct Window {
    ~Window() {
        if (window != nullptr) {
            SDL_DestroyWindow(window);
        }
        SDL_Quit();
    }
    // False when this machine cannot give an OpenGL 3.3 window (no display, no GPU driver): the test is then skipped.
    bool open() {
        if (SDL_Init(SDL_INIT_VIDEO) != 0) {
            return false;
        }
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        window = SDL_CreateWindow("gl test", 0, 0, kWidth, kHeight, SDL_WINDOW_HIDDEN | SDL_WINDOW_OPENGL);
        return window != nullptr;
    }
    SDL_Window* window = nullptr;
};

struct Scene {
    Scene() : screen(40, 10, 10) {
        witty::Parser parser(screen, [](const std::string&) {});
        parser.feed("Hello \x1b[1mbold\x1b[0m \x1b[31mred\x1b[0m \x1b[7minverse\x1b[0m \x1b[4munder\x1b[0m\r\n"
                    "\x1b[48;2;20;80;160m  blue background  \x1b[0m \x1b[9mstrike\x1b[0m \xe3\x82\xab\xe3\x82\xbf\r\n"
                    "The quick brown fox jumps over the lazy dog 0123456789\r\n");
        witty::PaneView pane;
        pane.frame.screen = &screen;
        pane.x = 12.0f;
        pane.y = 30.0f;
        pane.width = static_cast<float>(kWidth) - 24.0f;
        pane.height = static_cast<float>(kHeight) - 40.0f;
        pane.focused = true;
        view.panes.push_back(pane);
        view.window_width = static_cast<float>(kWidth);
        view.tab_bar_height = 24.0f;
        view.tab_labels = {L"one", L"two"};
        view.active_tab = 0;
    }
    witty::Screen screen;
    witty::SceneView view;
};

struct Difference {
    int different = 0;  // pixels where a channel differs by more than the tolerance
    int largest = 0;
};

Difference compare(witty::Renderer& left, witty::Renderer& right, int tolerance) {
    Difference result;
    for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kWidth; ++x) {
            std::uint32_t a = 0;
            std::uint32_t b = 0;
            if (!left.read_pixel(x, y, a) || !right.read_pixel(x, y, b)) {
                result.different = kWidth * kHeight;
                return result;
            }
            int worst = 0;
            for (int shift = 0; shift <= 16; shift += 8) {
                int d = std::abs(static_cast<int>((a >> shift) & 0xFF) - static_cast<int>((b >> shift) & 0xFF));
                worst = d > worst ? d : worst;
            }
            result.largest = worst > result.largest ? worst : result.largest;
            result.different += worst > tolerance ? 1 : 0;
        }
    }
    return result;
}

// WITTY_GL_DUMP=<folder> writes every picture as a PPM, to look at.
void dump(witty::Renderer& renderer, const std::string& name) {
    const char* folder = std::getenv("WITTY_GL_DUMP");
    if (folder == nullptr) {
        return;
    }
    std::string path = std::string(folder) + "/" + name + ".ppm";
    std::FILE* file = std::fopen(path.c_str(), "wb");
    if (file == nullptr) {
        return;
    }
    std::fprintf(file, "P6\n%d %d\n255\n", kWidth, kHeight);
    for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kWidth; ++x) {
            std::uint32_t pixel = 0;
            renderer.read_pixel(x, y, pixel);
            std::uint8_t rgb[3] = {static_cast<std::uint8_t>(pixel >> 16), static_cast<std::uint8_t>(pixel >> 8), static_cast<std::uint8_t>(pixel)};
            std::fwrite(rgb, 1, 3, file);
        }
    }
    std::fclose(file);
}

// A smooth 16x16 picture with a fading alpha, shown once below and once above the text, scaled and cropped.
int check_images(witty::Renderer& gl, witty::Renderer& software) {
    Scene scene;
    auto image = std::make_shared<witty::Image>();
    image->id = 7;
    image->width = 16;
    image->height = 16;
    image->format = witty::ImageFormat::Rgba;
    for (int y = 0; y < 16; ++y) {
        for (int x = 0; x < 16; ++x) {
            image->data += std::string{static_cast<char>(x * 16), static_cast<char>(y * 16), static_cast<char>(200),
                                       static_cast<char>(255 - x * 8)};
        }
    }
    witty::VisiblePlacement below;
    below.image = image;
    below.column = 20;
    below.row = 1;
    below.display_width = 96;
    below.display_height = 96;
    below.source_width = 16;
    below.source_height = 16;
    below.z_index = -1;
    witty::VisiblePlacement above = below;
    above.column = 30;
    above.row = 4;
    above.offset_x = 3;
    above.offset_y = 5;
    above.source_x = 4;
    above.source_y = 4;
    above.source_width = 8;
    above.source_height = 8;
    above.display_width = 64;
    above.display_height = 64;
    above.z_index = 0;
    scene.view.panes[0].placements = {below, above};
    CHECK(gl.draw(scene.view));
    CHECK(software.draw(scene.view));
    dump(gl, "images_gl");
    dump(software, "images_software");
    Difference difference = compare(gl, software, 10);
    std::fprintf(stderr, "images: %d of %d pixels differ by more than 10 (largest %d)\n", difference.different, kWidth * kHeight,
                 difference.largest);
    CHECK(static_cast<double>(difference.different) <= 0.01 * kWidth * kHeight);
    // The image really is on screen: a pixel inside the first one is not the plain background.
    std::uint32_t inside = 0;
    std::uint32_t background = 0;
    CHECK(gl.read_pixel(static_cast<int>(20 * gl.cell_width()) + 40, 30 + static_cast<int>(gl.cell_height()) + 40, inside));
    CHECK(gl.read_pixel(kWidth - 3, kHeight - 3, background));
    CHECK(inside != background);
    return 0;
}

int check_look(witty::Renderer& gl, witty::Renderer& software, const char* name, const std::string& theme_name, bool rain,
               int tolerance, double allowed_share) {
    Scene scene;
    std::optional<witty::Theme> theme = witty::builtin_theme(theme_name);
    CHECK(theme.has_value());
    scene.view.theme = *theme;
    scene.view.screensaver_running = rain;
    scene.view.effect_time_ms = 1234;
    CHECK(gl.draw(scene.view));
    CHECK(software.draw(scene.view));
    dump(gl, std::string(name) + "_gl");
    dump(software, std::string(name) + "_software");
    Difference difference = compare(gl, software, tolerance);
    std::fprintf(stderr, "%s: %d of %d pixels differ by more than %d (largest %d)\n", name, difference.different,
                 kWidth * kHeight, tolerance, difference.largest);
    CHECK(static_cast<double>(difference.different) <= allowed_share * kWidth * kHeight);
    return 0;
}

}  // namespace

int main() {
    Window window;
    if (!window.open()) {
        std::fprintf(stderr, "SKIP: no OpenGL 3.3 window (%s)\n", SDL_GetError());
        return 0;
    }
    std::unique_ptr<witty::GlRenderer> gl;
    try {
        gl = std::make_unique<witty::GlRenderer>(window.window, kWidth, kHeight, kFontSize, "");
    } catch (const std::exception& error) {
        std::fprintf(stderr, "SKIP: %s\n", error.what());
        return 0;
    }
    witty::SoftwareRenderer software(nullptr, kWidth, kHeight, kFontSize, "");
    CHECK(gl->cell_width() == software.cell_width() && gl->cell_height() == software.cell_height());
    // The plain look is the same picture, up to rounding of the blending.
    if (check_look(*gl, software, "plain", "campbell", false, 3, 0.002) != 0) {
        return 1;
    }
    if (check_look(*gl, software, "crt", "retro-green", false, 6, 0.02) != 0) {
        return 1;
    }
    // Retro moves with the time; the GPU version uses the same motion numbers.
    if (check_look(*gl, software, "retro", "matrix", false, 8, 0.05) != 0) {
        return 1;
    }
    if (check_look(*gl, software, "crawl", "star-wars", false, 12, 0.05) != 0) {
        return 1;
    }
    if (check_images(*gl, software) != 0) {
        return 1;
    }
    // The rain is smoother on the GPU (the CPU version steps from row to row): only the dimmed background must match.
    if (check_look(*gl, software, "rain", "campbell", true, 12, 0.5) != 0) {
        return 1;
    }
    return 0;
}
