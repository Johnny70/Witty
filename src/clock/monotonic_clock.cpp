// MODULE: clock/monotonic_clock
// RESPONSIBILITY: Implementation of monotonic_milliseconds with std::chrono::steady_clock.
// DEPENDS ON: clock/monotonic_clock.h
// EXPOSES: see monotonic_clock.h
#include "clock/monotonic_clock.h"

#include <chrono>

namespace witty {

std::uint64_t monotonic_milliseconds() {
    std::chrono::steady_clock::duration since_start = std::chrono::steady_clock::now().time_since_epoch();
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(since_start).count());
}

}  // namespace witty
