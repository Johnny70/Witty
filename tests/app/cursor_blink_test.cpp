// MODULE: tests/app/cursor_blink_test
// RESPONSIBILITY: Test the blink phase of the cursor.
// DEPENDS ON: app/cursor_blink.h
// EXPOSES: main
#include "app/cursor_blink.h"
#include "check.h"

namespace {

int test_phase_alternates_every_half_period() {
    const std::uint64_t half = witty::kCursorBlinkHalfPeriodMs;
    CHECK(witty::cursor_blink_visible(0));
    CHECK(witty::cursor_blink_visible(half - 1));
    CHECK(!witty::cursor_blink_visible(half));
    CHECK(!witty::cursor_blink_visible(2 * half - 1));
    CHECK(witty::cursor_blink_visible(2 * half));
    return 0;
}

}  // namespace

int main() { return test_phase_alternates_every_half_period() == 0 ? 0 : 1; }
