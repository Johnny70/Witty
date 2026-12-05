// MODULE: app/tick_rate
// RESPONSIBILITY: Decide how often the window ticks: slowly normally, faster while an animation (the screensaver) runs.
// DEPENDS ON: standard library
// EXPOSES: kIdleTickMilliseconds, kAnimationTickMilliseconds, tick_milliseconds
#pragma once

namespace witty {

constexpr unsigned kIdleTickMilliseconds = 100;      // config reload, cursor blink, retro look
constexpr unsigned kAnimationTickMilliseconds = 33;  // about 30 pictures a second for the Matrix rain

// kAnimationTickMilliseconds while `animating`, else kIdleTickMilliseconds.
unsigned tick_milliseconds(bool animating);

}  // namespace witty
