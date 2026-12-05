// MODULE: render/retro_motion
// RESPONSIBILITY: Implementation of the retro screen motion.
// DEPENDS ON: render/retro_motion.h
// EXPOSES: see retro_motion.h
#include "render/retro_motion.h"

#include <algorithm>
#include <cmath>

namespace witty {

namespace {

constexpr double kTwoPi = 6.283185307179586;
constexpr double kBandSeconds = 6.0;  // one trip of the band down the screen
constexpr float kMaxFlicker = 0.1f;

float wave(double seconds, double cycles_per_second, double phase) {
    return static_cast<float>(std::sin(kTwoPi * cycles_per_second * seconds + phase));
}

}  // namespace

RetroMotion retro_motion(std::uint64_t time_ms) {
    double seconds = static_cast<double>(time_ms) / 1000.0;
    RetroMotion motion;
    motion.shift_x = 0.9f * wave(seconds, 0.31, 0.0) + 0.5f * wave(seconds, 1.7, 1.3);
    motion.shift_y = 0.4f * wave(seconds, 0.23, 0.5);
    float flicker = 0.045f + 0.035f * wave(seconds, 8.3, 0.0) + 0.02f * wave(seconds, 2.9, 2.0);
    motion.flicker_alpha = std::clamp(flicker, 0.0f, kMaxFlicker);
    motion.band_position = static_cast<float>(std::fmod(seconds / kBandSeconds, 1.0));
    return motion;
}

}  // namespace witty
