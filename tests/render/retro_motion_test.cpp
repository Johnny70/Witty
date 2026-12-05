// MODULE: tests/render/retro_motion_test
// RESPONSIBILITY: Check that the retro motion is deterministic, small and keeps moving.
// DEPENDS ON: render/retro_motion.h
// EXPOSES: main
#include <cmath>
#include <cstdint>

#include "check.h"
#include "render/retro_motion.h"

namespace {

constexpr std::uint64_t kStepMs = 100;
constexpr int kSteps = 3000;  // five minutes at the 100 ms tick

int test_same_time_gives_same_motion() {
    witty::RetroMotion first = witty::retro_motion(12345);
    witty::RetroMotion second = witty::retro_motion(12345);
    CHECK(first.shift_x == second.shift_x && first.shift_y == second.shift_y);
    CHECK(first.flicker_alpha == second.flicker_alpha && first.band_position == second.band_position);
    return 0;
}

int test_values_stay_small() {
    for (int step = 0; step < kSteps; ++step) {
        witty::RetroMotion motion = witty::retro_motion(static_cast<std::uint64_t>(step) * kStepMs);
        CHECK(std::fabs(motion.shift_x) <= 1.4f + 0.001f);
        CHECK(std::fabs(motion.shift_y) <= 0.4f + 0.001f);
        CHECK(motion.flicker_alpha >= 0.0f && motion.flicker_alpha <= 0.1f);
        CHECK(motion.band_position >= 0.0f && motion.band_position < 1.0f);
    }
    return 0;
}

int test_picture_keeps_moving() {
    witty::RetroMotion start = witty::retro_motion(0);
    bool wobble_changes = false;
    bool flicker_changes = false;
    bool band_changes = false;
    for (int step = 1; step < 100; ++step) {
        witty::RetroMotion later = witty::retro_motion(static_cast<std::uint64_t>(step) * kStepMs);
        wobble_changes = wobble_changes || later.shift_x != start.shift_x;
        flicker_changes = flicker_changes || later.flicker_alpha != start.flicker_alpha;
        band_changes = band_changes || later.band_position != start.band_position;
    }
    CHECK(wobble_changes && flicker_changes && band_changes);
    return 0;
}

}  // namespace

int main() {
    int failures = test_same_time_gives_same_motion() + test_values_stay_small() + test_picture_keeps_moving();
    return failures == 0 ? 0 : 1;
}
