// MODULE: tests/window/wheel_accumulator_test
// RESPONSIBILITY: Test wheel delta to notch conversion.
// DEPENDS ON: window/wheel_accumulator.h
// EXPOSES: main
#include "check.h"
#include "window/wheel_accumulator.h"

namespace {

int test_whole_notches() {
    witty::WheelAccumulator wheel(120);
    CHECK(wheel.add(120) == 1);
    CHECK(wheel.add(-240) == -2);
    return 0;
}

int test_fractions_accumulate() {
    witty::WheelAccumulator wheel(120);
    CHECK(wheel.add(60) == 0);
    CHECK(wheel.add(60) == 1);
    CHECK(wheel.add(-60) == 0);
    return 0;
}

}  // namespace

int main() {
    int failures = test_whole_notches() + test_fractions_accumulate();
    return failures == 0 ? 0 : 1;
}
