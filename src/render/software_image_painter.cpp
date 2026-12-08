// MODULE: render/software_image_painter
// RESPONSIBILITY: Implementation of paint_images_software.
// DEPENDS ON: render/software_image_painter.h, log/log.h
// EXPOSES: see software_image_painter.h
#include "render/software_image_painter.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <list>
#include <memory>
#include <string>

#include "log/log.h"
#include "render/png_decoder.h"

namespace witty {

namespace {

constexpr size_t kCachedImages = 16;

struct Decoded {
    std::shared_ptr<const Image> image;  // keeps the key address from being reused
    std::vector<std::uint8_t> bgra;      // premultiplied; empty when the image cannot be shown
};

std::list<Decoded>& cache() {
    static std::list<Decoded> entries;
    return entries;
}

// The decoded pixels of `image` (most recently used first in the cache); null when it cannot be decoded.
const std::vector<std::uint8_t>* decoded_pixels(const std::shared_ptr<const Image>& image) {
    std::list<Decoded>& entries = cache();
    for (auto entry = entries.begin(); entry != entries.end(); ++entry) {
        if (entry->image == image) {
            entries.splice(entries.begin(), entries, entry);
            return entries.front().bgra.empty() ? nullptr : &entries.front().bgra;
        }
    }
    Decoded decoded;
    decoded.image = image;
    std::string error;
    if (image->format == ImageFormat::Png) {
        if (!decode_png_to_bgra(image->data, image->width, image->height, decoded.bgra, error)) {
            log_error("graphics", "image " + std::to_string(image->id) + ": " + error);
            decoded.bgra.clear();
        }
    } else if (image->data.size() == static_cast<size_t>(image->width) * static_cast<size_t>(image->height) * 4) {
        decoded.bgra.resize(image->data.size());
        for (size_t offset = 0; offset + 3 < image->data.size(); offset += 4) {
            unsigned alpha = static_cast<std::uint8_t>(image->data[offset + 3]);
            for (size_t channel = 0; channel < 3; ++channel) {
                unsigned value = static_cast<std::uint8_t>(image->data[offset + channel]);
                decoded.bgra[offset + 2 - channel] = static_cast<std::uint8_t>((value * alpha + 127) / 255);
            }
            decoded.bgra[offset + 3] = static_cast<std::uint8_t>(alpha);
        }
    }
    entries.push_front(std::move(decoded));
    while (entries.size() > kCachedImages) {
        entries.pop_back();
    }
    return entries.front().bgra.empty() ? nullptr : &entries.front().bgra;
}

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
        const std::vector<std::uint8_t>* pixels = decoded_pixels(placement.image);
        if (pixels == nullptr) {
            continue;
        }
        int left = static_cast<int>(std::lround(pane_x + static_cast<float>(placement.column) * cell_width)) + placement.offset_x;
        int top = static_cast<int>(std::lround(pane_y + static_cast<float>(placement.row) * cell_height)) + placement.offset_y;
        paint_one(canvas, placement, *pixels, left, top);
    }
}

}  // namespace witty
