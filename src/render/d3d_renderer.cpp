// MODULE: render/d3d_renderer
// RESPONSIBILITY: Implementation of D3dRenderer.
// DEPENDS ON: render/d3d_renderer.h, log/log.h
// EXPOSES: see d3d_renderer.h
#include "render/d3d_renderer.h"

#include <algorithm>
#include <stdexcept>

#include "log/log.h"
#include "render/rain_painter.h"

namespace witty {

D3dRenderer::D3dRenderer(HWND window, int width_pixels, int height_pixels, float font_size_pixels,
                         const std::wstring& font_family)
    : window_(window),
      width_pixels_(std::max(1, width_pixels)),
      height_pixels_(std::max(1, height_pixels)),
      font_family_(font_family),
      font_(font_size_pixels, font_family),
      device_(std::make_unique<GraphicsDevice>(window, width_pixels_, height_pixels_)) {}

float D3dRenderer::cell_width() const { return font_.cell_width(); }
float D3dRenderer::cell_height() const { return font_.cell_height(); }

int D3dRenderer::columns_for_width(int width_pixels) const {
    return std::max(1, static_cast<int>(static_cast<float>(width_pixels) / font_.cell_width()));
}

int D3dRenderer::rows_for_height(int height_pixels) const {
    return std::max(1, static_cast<int>(static_cast<float>(height_pixels) / font_.cell_height()));
}

bool D3dRenderer::set_font_size(float font_size_pixels) {
    try {
        font_ = DwriteFont(font_size_pixels, font_family_);
        rain_.clear();
    } catch (const std::runtime_error& error) {
        log_error("renderer", std::string("font change failed, keeping the old font: ") + error.what());
        return false;
    }
    return true;
}

void D3dRenderer::drop_device() {
    images_.clear();
    crawl_.clear();
    retro_.clear();
    device_.reset();
}

bool D3dRenderer::ensure_device() {
    if (device_ != nullptr) {
        return true;
    }
    try {
        device_ = std::make_unique<GraphicsDevice>(window_, width_pixels_, height_pixels_);
    } catch (const std::runtime_error& error) {
        log_error("renderer", std::string("device recreation failed: ") + error.what());
        return false;
    }
    log_info("renderer", "graphics device recreated");
    return true;
}

void D3dRenderer::resize(int width_pixels, int height_pixels) {
    width_pixels_ = std::max(1, width_pixels);
    height_pixels_ = std::max(1, height_pixels);
    if (device_ == nullptr) {
        return;
    }
    try {
        device_->resize(width_pixels_, height_pixels_);
    } catch (const std::runtime_error& error) {
        log_error("renderer", std::string("resize failed, device will be recreated: ") + error.what());
        drop_device();
    }
}

HRESULT D3dRenderer::paint_with_effect(const SceneView& scene) {
    ID2D1DeviceContext* context = device_->context();
    if (scene.theme.effect == ScreenEffect::Crawl) {
        return crawl_.paint(context, font_, scene, images_);
    }
    if (scene.theme.effect == ScreenEffect::Retro || scene.theme.effect == ScreenEffect::Crt) {
        return retro_.paint(context, font_, scene, images_);
    }
    return paint_scene(context, font_, scene, images_);
}

bool D3dRenderer::draw(const SceneView& scene) {
    if (!ensure_device()) {
        return false;
    }
    HRESULT result = paint_with_effect(scene);
    if (SUCCEEDED(result) && scene.screensaver_running) {
        result = rain_.paint(device_->context(), font_, scene.effect_time_ms);
    }
    if (FAILED(result)) {
        log_error("renderer", "drawing failed (hresult " + std::to_string(static_cast<long>(result)) +
                                  "), device will be recreated");
        drop_device();
        return false;
    }
    return true;
}

bool D3dRenderer::paint(const SceneView& scene) {
    if (!draw(scene)) {
        return false;
    }
    try {
        if (device_->present()) {
            return true;
        }
        log_error("renderer", "device lost during present, device will be recreated");
    } catch (const std::runtime_error& error) {
        log_error("renderer", std::string("present failed: ") + error.what());
    }
    drop_device();
    return false;
}

bool D3dRenderer::read_pixel(int x, int y, std::uint32_t& bgra) {
    return device_ != nullptr && device_->read_pixel(x, y, bgra);
}

}  // namespace witty
