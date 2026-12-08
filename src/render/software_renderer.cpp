// MODULE: render/software_renderer
// RESPONSIBILITY: Implementation of SoftwareRenderer.
// DEPENDS ON: render/software_renderer.h, render/software_frame_painter.h, render/font_locator_posix.h,
//             render/sdl_presenter.h, log/log.h
// EXPOSES: see software_renderer.h
#include "render/software_renderer.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "log/log.h"
#include "render/font_locator_posix.h"
#include "render/sdl_presenter.h"
#include "render/software_frame_painter.h"

namespace witty {

SoftwareRenderer::SoftwareRenderer(NativeWindowHandle window, int width_pixels, int height_pixels,
                                   float font_size_pixels, const std::string& font_family)
    : window_(window), font_family_(font_family) {
    std::string error;
    font_ = load_font(font_size_pixels, error);
    if (font_ == nullptr) {
        throw std::runtime_error("no usable font: " + error);
    }
    canvas_.resize(width_pixels, height_pixels);
}

std::unique_ptr<FreetypeFont> SoftwareRenderer::load_font(float font_size_pixels, std::string& error) const {
    std::filesystem::path regular = find_font_file(font_family_, false);
    if (regular.empty()) {
        error = "fontconfig found no font for '" + font_family_ + "'";
        return nullptr;
    }
    std::unique_ptr<FreetypeFont> font = std::make_unique<FreetypeFont>();
    if (!font->load(regular, find_font_file(font_family_, true), font_size_pixels, error)) {
        return nullptr;
    }
    return font;
}

int SoftwareRenderer::columns_for_width(int width_pixels) const {
    return std::max(1, static_cast<int>(std::floor(static_cast<float>(width_pixels) / font_->cell_width())));
}

int SoftwareRenderer::rows_for_height(int height_pixels) const {
    return std::max(1, static_cast<int>(std::floor(static_cast<float>(height_pixels) / font_->cell_height())));
}

bool SoftwareRenderer::set_font_size(float font_size_pixels) {
    std::string error;
    std::unique_ptr<FreetypeFont> font = load_font(font_size_pixels, error);
    if (font == nullptr) {
        log_error("render", "font size not changed: " + error);
        return false;
    }
    font_ = std::move(font);
    return true;
}

void SoftwareRenderer::resize(int width_pixels, int height_pixels) { canvas_.resize(width_pixels, height_pixels); }

bool SoftwareRenderer::draw(const SceneView& scene) {
    paint_frame_software(canvas_, effect_scratch_, *font_, scene);
    return true;
}

bool SoftwareRenderer::paint(const SceneView& scene) {
    if (!draw(scene)) {
        return false;
    }
    if (window_ == nullptr) {
        return true;
    }
    return present_pixels(window_, canvas_.pixels(), canvas_.width(), canvas_.height());
}

bool SoftwareRenderer::read_pixel(int x, int y, std::uint32_t& bgra) {
    if (x < 0 || y < 0 || x >= canvas_.width() || y >= canvas_.height()) {
        return false;
    }
    bgra = canvas_.pixel_at(x, y);
    return true;
}

bool SoftwareRenderer::paces_to_display() const { return presents_with_vsync(window_); }

}  // namespace witty
