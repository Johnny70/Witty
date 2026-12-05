// MODULE: render/renderer
// RESPONSIBILITY: The renderer the application talks to: cell metrics, resize, draw one scene. One implementation per platform.
// DEPENDS ON: render/scene_view.h, window/native_window_handle.h
// EXPOSES: Renderer, create_renderer
#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "render/scene_view.h"
#include "window/native_window_handle.h"

namespace witty {

class Renderer {
public:
    virtual ~Renderer() = default;

    virtual float cell_width() const = 0;
    virtual float cell_height() const = 0;
    // Number of whole cells that fit, never below 1.
    virtual int columns_for_width(int width_pixels) const = 0;
    virtual int rows_for_height(int height_pixels) const = 0;

    // Rebuilds the font at a new size (pixels). Returns false and keeps the old font on failure.
    virtual bool set_font_size(float font_size_pixels) = 0;

    // Failures are logged and handled by recreating the device on the next call.
    virtual void resize(int width_pixels, int height_pixels) = 0;
    // draw() renders into the back buffer, paint() = draw() + present. Both return false on failure.
    virtual bool draw(const SceneView& scene) = 0;
    virtual bool paint(const SceneView& scene) = 0;
    // True when paint() waits for the screen's next refresh (vsync), so painting again at once gives one picture per
    // refresh. False: painting again at once would spin the processor.
    virtual bool paces_to_display() const { return false; }
    // Reads one pixel of the last drawn frame as 0xAARRGGBB. Returns false when it cannot be read.
    virtual bool read_pixel(int x, int y, std::uint32_t& bgra) = 0;
};

// Creates the renderer of this platform for `window`. `font_family` is UTF-8, empty = the platform default.
// Throws std::runtime_error when the graphics system cannot be set up.
std::unique_ptr<Renderer> create_renderer(NativeWindowHandle window, int width_pixels, int height_pixels,
                                          float font_size_pixels, const std::string& font_family);

}  // namespace witty
