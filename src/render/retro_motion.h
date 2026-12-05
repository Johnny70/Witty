// MODULE: render/retro_motion
// RESPONSIBILITY: How the old CRT screen moves over time: slight wobble, brightness flicker and a slow rolling band.
// DEPENDS ON: standard library
// EXPOSES: RetroMotion, retro_motion
#pragma once

#include <cstdint>

namespace witty {

struct RetroMotion {
    float shift_x = 0.0f;        // picture offset in pixels
    float shift_y = 0.0f;
    float flicker_alpha = 0.0f;  // 0 ... 0.1: how much black is laid over the picture
    float band_position = 0.0f;  // 0 ... 1: where the bright band is on its way down
};

// A pure function of the time: the same milliseconds give the same motion. The values stay small on purpose
// (about one pixel of wobble, a few percent of flicker) so that reading is not disturbed.
RetroMotion retro_motion(std::uint64_t time_ms);

}  // namespace witty
