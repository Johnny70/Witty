// MODULE: tests/clock/monotonic_clock_test
// RESPONSIBILITY: Test that the clock never goes backwards and advances while time passes.
// DEPENDS ON: clock/monotonic_clock.h
// EXPOSES: main
#include <chrono>
#include <cstdint>
#include <thread>

#include "check.h"
#include "clock/monotonic_clock.h"

namespace {

int test_clock_never_goes_backwards() {
    std::uint64_t first = witty::monotonic_milliseconds();
    std::uint64_t second = witty::monotonic_milliseconds();
    CHECK(second >= first);
    return 0;
}

int test_clock_advances_while_time_passes() {
    std::uint64_t before = witty::monotonic_milliseconds();
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    std::uint64_t after = witty::monotonic_milliseconds();
    CHECK(after - before >= 25);
    return 0;
}

}  // namespace

int main() {
    int failures = test_clock_never_goes_backwards() + test_clock_advances_while_time_passes();
    return failures == 0 ? 0 : 1;
}
