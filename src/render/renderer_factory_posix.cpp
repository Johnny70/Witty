// MODULE: render/renderer_factory_posix
// RESPONSIBILITY: create_renderer for Linux: the OpenGL renderer, or the SoftwareRenderer when OpenGL cannot be had.
// DEPENDS ON: render/renderer.h, render/gl_renderer.h, render/software_renderer.h, log/log.h
// EXPOSES: see renderer.h
#include <cstdlib>
#include <exception>
#include <string>

#include "log/log.h"
#include "render/gl_renderer.h"
#include "render/renderer.h"
#include "render/software_renderer.h"

namespace witty {

namespace {

// WITTY_RENDERER=software forces the CPU renderer (for a broken graphics driver, or to compare the two).
bool software_forced() {
    const char* choice = std::getenv("WITTY_RENDERER");
    return choice != nullptr && std::string(choice) == "software";
}

}  // namespace

std::unique_ptr<Renderer> create_renderer(NativeWindowHandle window, int width_pixels, int height_pixels,
                                          float font_size_pixels, const std::string& font_family) {
    if (window != nullptr && !software_forced()) {
        try {
            return std::make_unique<GlRenderer>(window, width_pixels, height_pixels, font_size_pixels, font_family);
        } catch (const std::exception& error) {
            log_info("render", std::string("OpenGL is not used, drawing on the processor: ") + error.what());
        }
    }
    return std::make_unique<SoftwareRenderer>(window, width_pixels, height_pixels, font_size_pixels, font_family);
}

}  // namespace witty
