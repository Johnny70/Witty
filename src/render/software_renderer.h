// MODULE: render/software_renderer
// RESPONSIBILITY: The Linux Renderer: paints scenes on a CPU pixel canvas and shows them in the SDL window.
// DEPENDS ON: render/renderer.h, render/pixel_canvas.h, render/freetype_font.h
// EXPOSES: SoftwareRenderer
#pragma once

#include <memory>
#include <string>

#include "render/freetype_font.h"
#include "render/pixel_canvas.h"
#include "render/renderer.h"

namespace witty {

class SoftwareRenderer final : public Renderer {
public:
    // `window` may be null (nothing is shown, the canvas can still be read). Throws std::runtime_error when
    // no font can be loaded.
    SoftwareRenderer(NativeWindowHandle window, int width_pixels, int height_pixels, float font_size_pixels,
                     const std::string& font_family);

    float cell_width() const override { return font_->cell_width(); }
    float cell_height() const override { return font_->cell_height(); }
    int columns_for_width(int width_pixels) const override;
    int rows_for_height(int height_pixels) const override;
    bool set_font_size(float font_size_pixels) override;
    void resize(int width_pixels, int height_pixels) override;
    bool draw(const SceneView& scene) override;
    bool paint(const SceneView& scene) override;
    bool read_pixel(int x, int y, std::uint32_t& bgra) override;
    bool paces_to_display() const override;  // true when the window is presented with vsync

private:
    std::unique_ptr<FreetypeFont> load_font(float font_size_pixels, std::string& error) const;

    NativeWindowHandle window_;
    std::string font_family_;
    std::unique_ptr<FreetypeFont> font_;
    PixelCanvas canvas_;
    PixelCanvas effect_scratch_;  // second picture for the crawl effect
};

}  // namespace witty
