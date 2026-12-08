// MODULE: app/tick_rate
// RESPONSIBILITY: Decide how often the window ticks: slowly normally, faster while an animation (the screensaver) runs.
// DEPENDS ON: standard library
// EXPOSES: kIdleTickMilliseconds, kAnimationTickMilliseconds, tick_milliseconds
#pragma once

namespace witty {

constexpr unsigned kIdleTickMilliseconds = 100;      // config reload, cursor blink
constexpr unsigned kAnimationTickMilliseconds = 33;  // about 30 pictures a second for the Matrix rain and the flicker of the retro look

// kAnimationTickMilliseconds while `animating`, else kIdleTickMilliseconds.
unsigned tick_milliseconds(bool animating);

}  // namespace witty
