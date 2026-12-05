// MODULE: app/click_counter
// RESPONSIBILITY: Count quick repeated clicks at the same place (1 = single, 2 = double, 3 = triple).
// DEPENDS ON: standard library
// EXPOSES: ClickCounter
#pragma once

#include <cstdint>

namespace witty {

class ClickCounter {
public:
    // `interval_ms` is the longest time between two clicks of one series; `slop_pixels` how far the
    // pointer may move. The fourth click starts a new series.
    ClickCounter(std::uint64_t interval_ms, int slop_pixels);

    // Call for every left press; returns the number of this click in its series (1..3).
    int register_click(std::uint64_t time_ms, int x, int y);

private:
    std::uint64_t interval_ms_;
    int slop_pixels_;
    bool has_previous_ = false;
    std::uint64_t previous_time_ms_ = 0;
    int previous_x_ = 0;
    int previous_y_ = 0;
    int count_ = 0;
};

}  // namespace witty
