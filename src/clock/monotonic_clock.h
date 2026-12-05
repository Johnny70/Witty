// MODULE: clock/monotonic_clock
// RESPONSIBILITY: Milliseconds from a clock that only moves forward; the time base of idle, blink and effect timing.
// DEPENDS ON: standard library
// EXPOSES: monotonic_milliseconds
#pragma once

#include <cstdint>

namespace witty {

// Milliseconds since an arbitrary start (not the wall clock). Never decreases; only differences mean anything.
std::uint64_t monotonic_milliseconds();

}  // namespace witty
