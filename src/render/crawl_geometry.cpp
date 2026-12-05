// MODULE: render/crawl_geometry
// RESPONSIBILITY: Implementation of the crawl geometry.
// DEPENDS ON: render/crawl_geometry.h
// EXPOSES: see crawl_geometry.h
#include "render/crawl_geometry.h"

#include <algorithm>
#include <cstdint>

namespace witty {

namespace {

constexpr float kPixelsPerStar = 5000.0f;
constexpr int kMaxStars = 500;
constexpr std::uint32_t kStarSeed = 20251128;

}  // namespace

// The matrix writes this formula as a 4x4 matrix: x' = center + (x - center) / w,
// y' = height * (1 - stretch * v / w), with v = 1 - y / height (0 at the bottom, 1 at the top)
// and w = 1 + depth * v.
std::array<float, 16> crawl_matrix(float width, float height, float tilt) {
    float center = width / 2.0f;
    float depth = kCrawlDepth * tilt;
    float stretch = (1.0f - kFarEdgeShare) * (1.0f + depth);  // puts the far edge at kFarEdgeShare of the height
    return {1.0f, 0.0f, 0.0f, 0.0f,
            -center * depth / height, stretch - depth, 0.0f, -depth / height,
            0.0f, 0.0f, 1.0f, 0.0f,
            center * depth, height * (1.0f + depth - stretch), 0.0f, 1.0f + depth};
}

CrawlPoint crawl_map_point(float x, float y, float width, float height, float tilt) {
    std::array<float, 16> m = crawl_matrix(width, height, tilt);
    float out_x = x * m[0] + y * m[4] + m[12];
    float out_y = x * m[1] + y * m[5] + m[13];
    float out_w = x * m[3] + y * m[7] + m[15];
    return {out_x / out_w, out_y / out_w};
}

float crawl_far_edge_y(float height, float tilt) { return crawl_map_point(0.0f, 0.0f, 1.0f, height, tilt).y; }

std::vector<Star> crawl_stars(float width, float sky_height) {
    std::vector<Star> stars;
    if (width <= 0.0f || sky_height <= 0.0f) {
        return stars;
    }
    int count = std::min(kMaxStars, static_cast<int>(width * sky_height / kPixelsPerStar));
    std::uint32_t state = kStarSeed;
    auto next_fraction = [&state]() {
        state = state * 1664525u + 1013904223u;
        return static_cast<float>(state >> 8) / 16777216.0f;
    };
    for (int index = 0; index < count; ++index) {
        Star star;
        star.x = next_fraction() * width;
        star.y = next_fraction() * sky_height;
        star.brightness = 0.25f + 0.75f * next_fraction();
        star.size = next_fraction() > 0.85f ? 2.0f : 1.0f;
        stars.push_back(star);
    }
    return stars;
}

}  // namespace witty
