// MODULE: render/pixel_canvas
// RESPONSIBILITY: Implementation of PixelCanvas.
// DEPENDS ON: render/pixel_canvas.h
// EXPOSES: see pixel_canvas.h
#include "render/pixel_canvas.h"

#include <algorithm>
#include <cmath>

namespace witty {

namespace {

constexpr float kByteMax = 255.0f;
constexpr std::uint32_t kOpaque = 0xFF000000u;

std::uint32_t channel_byte(float value) {
    float clamped = std::clamp(value, 0.0f, 1.0f);
    return static_cast<std::uint32_t>(std::lround(clamped * kByteMax));
}

// Mixes one 8-bit channel: `coverage` of the new value, the rest of the old one.
std::uint32_t mix_channel(std::uint32_t old_value, std::uint32_t new_value, std::uint32_t coverage) {
    return (old_value * (255 - coverage) + new_value * coverage + 127) / 255;
}

}  // namespace

std::uint32_t pack_color(const ColorF& color) {
    return kOpaque | (channel_byte(color.r) << 16) | (channel_byte(color.g) << 8) | channel_byte(color.b);
}

void PixelCanvas::resize(int width, int height) {
    width_ = std::max(width, 1);
    height_ = std::max(height, 1);
    pixels_.assign(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_), 0);
    clear_clip();
}

std::uint32_t PixelCanvas::pixel_at(int x, int y) const {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) {
        return 0;
    }
    return pixels_[static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) + static_cast<std::size_t>(x)];
}

void PixelCanvas::assign(const PixelCanvas& other) {
    width_ = other.width_;
    height_ = other.height_;
    pixels_ = other.pixels_;
    clear_clip();
}

void PixelCanvas::set_clip(int left, int top, int right, int bottom) {
    clip_left_ = std::clamp(left, 0, width_);
    clip_top_ = std::clamp(top, 0, height_);
    clip_right_ = std::clamp(right, clip_left_, width_);
    clip_bottom_ = std::clamp(bottom, clip_top_, height_);
}

void PixelCanvas::clear_clip() { set_clip(0, 0, width_, height_); }

void PixelCanvas::fill_rect(float left, float top, float right, float bottom, const ColorF& color) {
    int first_x = std::max(static_cast<int>(std::lround(left)), clip_left_);
    int first_y = std::max(static_cast<int>(std::lround(top)), clip_top_);
    int end_x = std::min(static_cast<int>(std::lround(right)), clip_right_);
    int end_y = std::min(static_cast<int>(std::lround(bottom)), clip_bottom_);
    std::uint32_t packed = pack_color(color);
    for (int y = first_y; y < end_y; ++y) {
        std::uint32_t* row = pixels_.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(width_);
        std::fill(row + first_x, row + std::max(first_x, end_x), packed);
    }
}

void PixelCanvas::blend_glyph(int origin_x, int origin_y, const GlyphBitmap& glyph, const ColorF& color) {
    std::uint32_t red = channel_byte(color.r);
    std::uint32_t green = channel_byte(color.g);
    std::uint32_t blue = channel_byte(color.b);
    float alpha = std::clamp(color.a, 0.0f, 1.0f);
    for (int row = 0; row < glyph.height; ++row) {
        int y = origin_y - glyph.top + row;
        if (y < clip_top_ || y >= clip_bottom_) {
            continue;
        }
        for (int column = 0; column < glyph.width; ++column) {
            int x = origin_x + glyph.left + column;
            std::uint32_t coverage =
                glyph.coverage[static_cast<std::size_t>(row) * static_cast<std::size_t>(glyph.width) + static_cast<std::size_t>(column)];
            coverage = static_cast<std::uint32_t>(std::lround(static_cast<float>(coverage) * alpha));
            if (x < clip_left_ || x >= clip_right_ || coverage == 0) {
                continue;
            }
            std::uint32_t& target = pixels_[static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) + static_cast<std::size_t>(x)];
            std::uint32_t mixed_red = mix_channel((target >> 16) & 0xFF, red, coverage);
            std::uint32_t mixed_green = mix_channel((target >> 8) & 0xFF, green, coverage);
            std::uint32_t mixed_blue = mix_channel(target & 0xFF, blue, coverage);
            target = kOpaque | (mixed_red << 16) | (mixed_green << 8) | mixed_blue;
        }
    }
}

void PixelCanvas::blend_premultiplied(int x, int y, std::uint8_t red, std::uint8_t green, std::uint8_t blue,
                                      std::uint8_t alpha) {
    if (x < clip_left_ || x >= clip_right_ || y < clip_top_ || y >= clip_bottom_ || alpha == 0) {
        return;
    }
    std::uint32_t& target = pixels_[static_cast<size_t>(y) * static_cast<size_t>(width_) + static_cast<size_t>(x)];
    unsigned keep = 255u - alpha;
    auto mix = [keep](unsigned source, unsigned destination) {
        return std::min(255u, source + (destination * keep + 127u) / 255u);
    };
    unsigned out_red = mix(red, (target >> 16) & 0xFFu);
    unsigned out_green = mix(green, (target >> 8) & 0xFFu);
    unsigned out_blue = mix(blue, target & 0xFFu);
    target = 0xFF000000u | (out_red << 16) | (out_green << 8) | out_blue;
}

}  // namespace witty
