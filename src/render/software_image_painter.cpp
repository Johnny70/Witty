// MODULE: render/software_image_painter
// RESPONSIBILITY: Implementation of paint_images_software.
// DEPENDS ON: render/software_image_painter.h, render/image_pixels.h
// EXPOSES: see software_image_painter.h
#include "render/software_image_painter.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "render/image_pixels.h"

namespace witty {

namespace {

// Bilinear sample of the premultiplied BGRA picture at (x, y) in pixel centers, edges clamped.
void sample(const std::vector<std::uint8_t>& pixels, int width, int height, float x, float y, float out[4]) {
    x = std::max(0.0f, std::min(x, static_cast<float>(width - 1)));
    y = std::max(0.0f, std::min(y, static_cast<float>(height - 1)));
    int x0 = static_cast<int>(x);
    int y0 = static_cast<int>(y);
    int x1 = std::min(x0 + 1, width - 1);
    int y1 = std::min(y0 + 1, height - 1);
    float fx = x - static_cast<float>(x0);
    float fy = y - static_cast<float>(y0);
    for (int channel = 0; channel < 4; ++channel) {
        auto at = [&](int px, int py) {
            return static_cast<float>(pixels[(static_cast<size_t>(py) * static_cast<size_t>(width) + static_cast<size_t>(px)) * 4 +
                                             static_cast<size_t>(channel)]);
        };
        float top = at(x0, y0) * (1.0f - fx) + at(x1, y0) * fx;
        float bottom = at(x0, y1) * (1.0f - fx) + at(x1, y1) * fx;
        out[channel] = top * (1.0f - fy) + bottom * fy;
    }
}

void paint_one(PixelCanvas& canvas, const VisiblePlacement& placement, const std::vector<std::uint8_t>& pixels,
               int left, int top) {
    int width = placement.display_width;
    int height = placement.display_height;
    const Image& image = *placement.image;
    for (int dy = 0; dy < height; ++dy) {
        float source_y = static_cast<float>(placement.source_y) +
                         (static_cast<float>(dy) + 0.5f) * static_cast<float>(placement.source_height) / static_cast<float>(height) - 0.5f;
        for (int dx = 0; dx < width; ++dx) {
            float source_x = static_cast<float>(placement.source_x) +
                             (static_cast<float>(dx) + 0.5f) * static_cast<float>(placement.source_width) / static_cast<float>(width) - 0.5f;
            float value[4];
            sample(pixels, image.width, image.height, source_x, source_y, value);  // B, G, R, A
            canvas.blend_premultiplied(left + dx, top + dy, static_cast<std::uint8_t>(std::lround(value[2])),
                                       static_cast<std::uint8_t>(std::lround(value[1])),
                                       static_cast<std::uint8_t>(std::lround(value[0])),
                                       static_cast<std::uint8_t>(std::lround(value[3])));
        }
    }
}

}  // namespace

void paint_images_software(PixelCanvas& canvas, float pane_x, float pane_y, float cell_width, float cell_height,
                           const std::vector<VisiblePlacement>& placements, bool below_text) {
    for (const VisiblePlacement& placement : placements) {
        if ((placement.z_index < 0) != below_text || placement.image == nullptr || placement.display_width <= 0 ||
            placement.display_height <= 0 || placement.source_width <= 0 || placement.source_height <= 0) {
            continue;
        }
        const std::vector<std::uint8_t>* pixels = decoded_image_pixels(placement.image);
        if (pixels == nullptr) {
            continue;
        }
        int left = static_cast<int>(std::lround(pane_x + static_cast<float>(placement.column) * cell_width)) + placement.offset_x;
        int top = static_cast<int>(std::lround(pane_y + static_cast<float>(placement.row) * cell_height)) + placement.offset_y;
        paint_one(canvas, placement, *pixels, left, top);
    }
}

}  // namespace witty
