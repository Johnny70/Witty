// MODULE: app/cursor_blink
// RESPONSIBILITY: The on/off phase of a blinking cursor for a given time.
// DEPENDS ON: standard library
// EXPOSES: cursor_blink_visible, kCursorBlinkHalfPeriodMs
#pragma once

#include <cstdint>

namespace witty {

constexpr std::uint64_t kCursorBlinkHalfPeriodMs = 530;

// True during the "on" half of the blink period; the phase starts "on" at time 0.
// `now_ms` is a monotonic clock in milliseconds.
bool cursor_blink_visible(std::uint64_t now_ms);

}  // namespace witty
