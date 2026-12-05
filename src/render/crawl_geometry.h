// MODULE: render/crawl_geometry
// RESPONSIBILITY: The numbers behind the Star Wars crawl: the perspective matrix, where the far end lands and the fixed star field.
// DEPENDS ON: standard library
// EXPOSES: kCrawlDepth, kFarEdgeShare, kNormalCrawlTilt, crawl_matrix, crawl_map_point, crawl_far_edge_y, Star, crawl_stars
#pragma once

#include <array>
#include <vector>

namespace witty {

// How fast the picture shrinks with distance (bigger = steeper) and how far the near rows are stretched
// upward. Fixed values: the same window size always gives the same picture.
constexpr float kCrawlDepth = 1.0f;
constexpr float kFarEdgeShare = 0.05f;   // the far edge always lands at 5 % of the height
constexpr float kNormalCrawlTilt = 1.0f;  // multiplies kCrawlDepth: below 1 a gentler skew, above 1 steeper

// The 4x4 matrix (row vectors, row-major, as D2D1_MATRIX_4X4_F) that tilts a `width` x `height` picture away:
// the bottom edge keeps its size, every row further up is narrower, closer to the next one and nearer the horizon.
std::array<float, 16> crawl_matrix(float width, float height, float tilt);

struct CrawlPoint {
    float x = 0.0f;
    float y = 0.0f;
};

// Where the point (x, y) of the flat picture lands (applies crawl_matrix with the perspective divide).
CrawlPoint crawl_map_point(float x, float y, float width, float height, float tilt);

// The y where the top edge of the flat picture lands: everything above it is sky.
float crawl_far_edge_y(float height, float tilt);

struct Star {
    float x = 0.0f;
    float y = 0.0f;
    float size = 1.0f;        // pixels
    float brightness = 1.0f;  // 0 ... 1
};

// A fixed star field (same arguments, same stars) in the area from y = 0 to `sky_height`.
std::vector<Star> crawl_stars(float width, float sky_height);

}  // namespace witty
