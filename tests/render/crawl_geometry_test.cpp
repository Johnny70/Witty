// MODULE: tests/render/crawl_geometry_test
// RESPONSIBILITY: Check the crawl matrix, the far edge and the fixed star field.
// DEPENDS ON: render/crawl_geometry.h
// EXPOSES: main
#include <cmath>

#include "check.h"
#include "render/crawl_geometry.h"

namespace {

constexpr float kWidth = 800.0f;
constexpr float kHeight = 600.0f;
constexpr float kTolerance = 0.01f;

bool near(float actual, float expected) { return std::fabs(actual - expected) < kTolerance; }

int test_bottom_edge_keeps_its_place() {
    witty::CrawlPoint left = witty::crawl_map_point(0.0f, kHeight, kWidth, kHeight, witty::kNormalCrawlTilt);
    witty::CrawlPoint right = witty::crawl_map_point(kWidth, kHeight, kWidth, kHeight, witty::kNormalCrawlTilt);
    CHECK(near(left.x, 0.0f) && near(left.y, kHeight));
    CHECK(near(right.x, kWidth) && near(right.y, kHeight));
    return 0;
}

int test_top_edge_is_narrower_and_higher_than_the_bottom() {
    witty::CrawlPoint left = witty::crawl_map_point(0.0f, 0.0f, kWidth, kHeight, witty::kNormalCrawlTilt);
    witty::CrawlPoint right = witty::crawl_map_point(kWidth, 0.0f, kWidth, kHeight, witty::kNormalCrawlTilt);
    CHECK(right.x - left.x < kWidth * 0.6f);
    CHECK(near((left.x + right.x) / 2.0f, kWidth / 2.0f));
    CHECK(left.y < kHeight / 2.0f);
    CHECK(near(left.y, witty::crawl_far_edge_y(kHeight, witty::kNormalCrawlTilt)));
    return 0;
}

int test_rows_come_closer_towards_the_far_end() {
    float near_step = witty::crawl_map_point(0.0f, kHeight, kWidth, kHeight, witty::kNormalCrawlTilt).y -
                      witty::crawl_map_point(0.0f, kHeight - 10.0f, kWidth, kHeight, witty::kNormalCrawlTilt).y;
    float far_step = witty::crawl_map_point(0.0f, 10.0f, kWidth, kHeight, witty::kNormalCrawlTilt).y -
                     witty::crawl_map_point(0.0f, 0.0f, kWidth, kHeight, witty::kNormalCrawlTilt).y;
    CHECK(far_step > 0.0f);
    CHECK(far_step < near_step);
    return 0;
}

int test_stars_are_fixed_and_inside_the_sky() {
    std::vector<witty::Star> first = witty::crawl_stars(kWidth, 200.0f);
    std::vector<witty::Star> second = witty::crawl_stars(kWidth, 200.0f);
    CHECK(!first.empty());
    CHECK(first.size() == second.size());
    for (size_t index = 0; index < first.size(); ++index) {
        CHECK(first[index].x == second[index].x && first[index].y == second[index].y);
        CHECK(first[index].x >= 0.0f && first[index].x < kWidth);
        CHECK(first[index].y >= 0.0f && first[index].y < 200.0f);
        CHECK(first[index].brightness > 0.0f && first[index].brightness <= 1.0f);
    }
    CHECK(witty::crawl_stars(0.0f, 200.0f).empty());
    return 0;
}

int test_tilt_changes_the_skew_but_not_the_far_edge() {
    float gentle = witty::crawl_map_point(0.0f, 0.0f, kWidth, kHeight, 0.3f).x;
    float normal = witty::crawl_map_point(0.0f, 0.0f, kWidth, kHeight, witty::kNormalCrawlTilt).x;
    float steep = witty::crawl_map_point(0.0f, 0.0f, kWidth, kHeight, 2.0f).x;
    CHECK(gentle < normal && normal < steep);  // the far edge is the narrower the steeper the tilt
    CHECK(near(witty::crawl_far_edge_y(kHeight, 0.3f), kHeight * witty::kFarEdgeShare));
    CHECK(near(witty::crawl_far_edge_y(kHeight, 2.0f), kHeight * witty::kFarEdgeShare));
    return 0;
}

}  // namespace

int main() {
    int failures = test_bottom_edge_keeps_its_place() + test_top_edge_is_narrower_and_higher_than_the_bottom() +
                   test_rows_come_closer_towards_the_far_end() + test_stars_are_fixed_and_inside_the_sky() +
                   test_tilt_changes_the_skew_but_not_the_far_edge();
    return failures == 0 ? 0 : 1;
}
