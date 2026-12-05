// MODULE: render/renderer_factory_windows
// RESPONSIBILITY: create_renderer for Windows: a Direct3D 11 / Direct2D renderer.
// DEPENDS ON: render/renderer.h, render/d3d_renderer.h, text/text_encoding.h
// EXPOSES: see renderer.h
#include "render/renderer.h"

#include <windows.h>

#include "render/d3d_renderer.h"
#include "text/text_encoding.h"

namespace witty {

std::unique_ptr<Renderer> create_renderer(NativeWindowHandle window, int width_pixels, int height_pixels,
                                          float font_size_pixels, const std::string& font_family) {
    return std::make_unique<D3dRenderer>(static_cast<HWND>(window), width_pixels, height_pixels, font_size_pixels,
                                         utf16_from_utf8(font_family));
}

}  // namespace witty
