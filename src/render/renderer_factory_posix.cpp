// MODULE: render/renderer_factory_posix
// RESPONSIBILITY: create_renderer for Linux: a SoftwareRenderer.
// DEPENDS ON: render/renderer.h, render/software_renderer.h
// EXPOSES: see renderer.h
#include "render/renderer.h"
#include "render/software_renderer.h"

namespace witty {

std::unique_ptr<Renderer> create_renderer(NativeWindowHandle window, int width_pixels, int height_pixels,
                                          float font_size_pixels, const std::string& font_family) {
    return std::make_unique<SoftwareRenderer>(window, width_pixels, height_pixels, font_size_pixels, font_family);
}

}  // namespace witty
