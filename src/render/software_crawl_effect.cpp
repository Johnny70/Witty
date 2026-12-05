// MODULE: render/software_crawl_effect
// RESPONSIBILITY: Implementation of paint_scene_crawl_software.
// DEPENDS ON: render/software_crawl_effect.h, render/software_scene_painter.h, render/crawl_geometry.h,
//             render/color_resolver.h
// EXPOSES: see software_crawl_effect.h
#include "render/software_crawl_effect.h"

#include <algorithm>
#include <cmath>

#include "render/color_resolver.h"
#include "render/crawl_geometry.h"
#include "render/software_scene_painter.h"

namespace witty {

namespace {

constexpr float kFadeShare = 0.1f;  // how much of the picture below the far edge fades out
constexpr float kByteMax = 255.0f;

// The typing line stays in front: panes move down until the cursor line of the focused pane (the first pane
// when none has focus) rests on the bottom edge. Older lines then run away upward.
SceneView flat_scene_with_cursor_in_front(const SceneView& scene, const GlyphSource& font, float window_height) {
    SceneView moved = scene;
    moved.tab_bar_height = 0.0f;  // the tab bar is drawn flat afterwards
    if (moved.panes.empty() || moved.panes[0].frame.screen == nullptr) {
        return moved;
    }
    std::size_t lead = 0;
    for (std::size_t index = 0; index < moved.panes.size(); ++index) {
        if (moved.panes[index].focused) {
            lead = index;
            break;
        }
    }
    const PaneView& pane = moved.panes[lead];
    float cursor_bottom = pane.y + static_cast<float>(pane.frame.screen->cursor_row() + 1) * font.cell_height();
    float shift = window_height - cursor_bottom;
    if (shift <= 0.0f) {
        return moved;
    }
    for (PaneView& each : moved.panes) {
        each.y += shift;
    }
    return moved;
}

void draw_stars(PixelCanvas& canvas) {
    for (const Star& star : crawl_stars(static_cast<float>(canvas.width()), static_cast<float>(canvas.height()))) {
        canvas.fill_rect(star.x, star.y, star.x + star.size, star.y + star.size,
                         make_color_f(0.85f * star.brightness, 0.90f * star.brightness, star.brightness, 1.0f));
    }
}

std::uint32_t channel_mix(std::uint32_t under, std::uint32_t over, float share) {
    return static_cast<std::uint32_t>(std::lround(static_cast<float>(under) * (1.0f - share) + static_cast<float>(over) * share));
}

// Bilinear sample of the flat picture (x and y are clamped to it).
std::uint32_t sample(const PixelCanvas& layer, float x, float y) {
    float clamped_x = std::clamp(x, 0.0f, static_cast<float>(layer.width() - 1));
    float clamped_y = std::clamp(y, 0.0f, static_cast<float>(layer.height() - 1));
    int x0 = static_cast<int>(clamped_x);
    int y0 = static_cast<int>(clamped_y);
    float fx = clamped_x - static_cast<float>(x0);
    float fy = clamped_y - static_cast<float>(y0);
    std::uint32_t result = 0xFF000000u;
    for (int shift = 0; shift <= 16; shift += 8) {
        auto at = [&](int px, int py) {
            return static_cast<float>((layer.pixel_at(std::min(px, layer.width() - 1), std::min(py, layer.height() - 1)) >> shift) & 0xFF);
        };
        float top = at(x0, y0) * (1.0f - fx) + at(x0 + 1, y0) * fx;
        float bottom = at(x0, y0 + 1) * (1.0f - fx) + at(x0 + 1, y0 + 1) * fx;
        result |= static_cast<std::uint32_t>(std::lround(top * (1.0f - fy) + bottom * fy)) << shift;
    }
    return result;
}

// Inverse of crawl_matrix for one destination row: the source row v (0 at the bottom, 1 at the top) and the
// factor w by which the row is narrower than the flat picture.
bool source_row(float dest_y, float height, float tilt, float& v, float& w) {
    float depth = kCrawlDepth * tilt;
    float stretch = (1.0f - kFarEdgeShare) * (1.0f + depth);
    float s = 1.0f - dest_y / height;
    float divisor = stretch - s * depth;
    if (divisor <= 0.0f) {
        return false;
    }
    v = s / divisor;
    w = 1.0f + depth * v;
    return v >= 0.0f && v <= 1.0f;
}

void draw_tilted_picture(PixelCanvas& canvas, const PixelCanvas& layer, float tilt) {
    int width = canvas.width();
    float height = static_cast<float>(canvas.height());
    float far_edge = crawl_far_edge_y(height, tilt);
    float fade_end = far_edge + (height - far_edge) * kFadeShare;
    float center = static_cast<float>(width) / 2.0f;
    std::uint32_t* target = canvas.mutable_pixels();
    for (int y = std::max(0, static_cast<int>(std::floor(far_edge))); y < canvas.height(); ++y) {
        float v = 0.0f;
        float w = 1.0f;
        float dest_y = static_cast<float>(y) + 0.5f;
        if (!source_row(dest_y, height, tilt, v, w)) {
            continue;
        }
        float opacity = fade_end > far_edge ? std::clamp((dest_y - far_edge) / (fade_end - far_edge), 0.0f, 1.0f) : 1.0f;
        float layer_y = height * (1.0f - v);
        for (int x = 0; x < width; ++x) {
            float layer_x = center + (static_cast<float>(x) + 0.5f - center) * w;
            if (layer_x < 0.0f || layer_x >= static_cast<float>(width)) {
                continue;
            }
            std::uint32_t over = sample(layer, layer_x, layer_y);
            std::uint32_t& under = target[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x)];
            under = 0xFF000000u | (channel_mix((under >> 16) & 0xFF, (over >> 16) & 0xFF, opacity) << 16) |
                    (channel_mix((under >> 8) & 0xFF, (over >> 8) & 0xFF, opacity) << 8) |
                    channel_mix(under & 0xFF, over & 0xFF, opacity);
        }
    }
}

}  // namespace

void paint_scene_crawl_software(PixelCanvas& canvas, PixelCanvas& layer, GlyphSource& font, const SceneView& scene) {
    layer.resize(canvas.width(), canvas.height());
    paint_scene_software(layer, font, flat_scene_with_cursor_in_front(scene, font, static_cast<float>(canvas.height())));
    canvas.clear_clip();
    canvas.fill_rect(0.0f, 0.0f, static_cast<float>(canvas.width()), static_cast<float>(canvas.height()),
                     color_from_rgb(scene.theme.background));
    draw_stars(canvas);
    float tilt = kNormalCrawlTilt * static_cast<float>(scene.theme.effect_strength) / 100.0f;
    draw_tilted_picture(canvas, layer, tilt);
    if (scene.tab_bar_height > 0.0f) {
        paint_tab_bar_software(canvas, font, scene);
    }
}

}  // namespace witty
