// MODULE: app/click_counter
// RESPONSIBILITY: Implementation of ClickCounter.
// DEPENDS ON: app/click_counter.h
// EXPOSES: see click_counter.h
#include "app/click_counter.h"

#include <cstdlib>

namespace witty {

namespace {
constexpr int kLongestSeries = 3;
}  // namespace

ClickCounter::ClickCounter(std::uint64_t interval_ms, int slop_pixels)
    : interval_ms_(interval_ms), slop_pixels_(slop_pixels) {}

int ClickCounter::register_click(std::uint64_t time_ms, int x, int y) {
    bool continues_series = has_previous_ && time_ms >= previous_time_ms_ &&
                            time_ms - previous_time_ms_ <= interval_ms_ &&
                            std::abs(x - previous_x_) <= slop_pixels_ &&
                            std::abs(y - previous_y_) <= slop_pixels_ && count_ < kLongestSeries;
    count_ = continues_series ? count_ + 1 : 1;
    has_previous_ = true;
    previous_time_ms_ = time_ms;
    previous_x_ = x;
    previous_y_ = y;
    return count_;
}

}  // namespace witty
