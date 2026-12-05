// MODULE: render/d3d_renderer
// RESPONSIBILITY: Public renderer: owns font and GPU device, recreates the device when lost.
// DEPENDS ON: render/graphics_device.h, render/dwrite_font.h, render/frame_painter.h, render/crawl_painter.h, render/retro_painter.h
// EXPOSES: D3dRenderer (the Windows implementation of Renderer)
#pragma once

#include <windows.h>

#include <cstdint>
#include <memory>
#include <string>

#include "render/crawl_painter.h"
#include "render/dwrite_font.h"
#include "render/frame_painter.h"
#include "render/graphics_device.h"
#include "render/image_bitmap_cache.h"
#include "render/rain_painter.h"
#include "render/renderer.h"
#include "render/retro_painter.h"

namespace witty {

class D3dRenderer final : public Renderer {
public:
    // Throws std::runtime_error when Direct3D, Direct2D or DirectWrite cannot be set up.
    D3dRenderer(HWND window, int width_pixels, int height_pixels, float font_size_pixels,
                const std::wstring& font_family);

    float cell_width() const override;
    float cell_height() const override;
    // Number of whole cells that fit, never below 1.
    int columns_for_width(int width_pixels) const override;
    int rows_for_height(int height_pixels) const override;

    // Rebuilds the font at a new size (pixels). Returns false and keeps the old font on failure.
    bool set_font_size(float font_size_pixels) override;

    // Failures are logged and handled by recreating the device on the next call.
    void resize(int width_pixels, int height_pixels) override;
    // draw() renders into the back buffer, paint() = draw() + present. Both return false on failure.
    bool draw(const SceneView& scene) override;
    bool paint(const SceneView& scene) override;
    bool paces_to_display() const override { return true; }  // Present(1, 0)
    bool read_pixel(int x, int y, std::uint32_t& bgra) override;

private:
    bool ensure_device();
    HRESULT paint_with_effect(const SceneView& scene);  // flat, crawl or retro, as the theme says
    void drop_device();

    HWND window_;
    int width_pixels_;
    int height_pixels_;
    std::wstring font_family_;
    DwriteFont font_;
    std::unique_ptr<GraphicsDevice> device_;
    ImageBitmapCache images_;  // bitmaps of device_, cleared whenever it is dropped
    CrawlPainter crawl_;       // layer and effect of device_, cleared whenever it is dropped
    RetroPainter retro_;       // same for the retro look
    RainPainter rain_;         // glyph layouts of font_, cleared whenever the font changes
};

}  // namespace witty
