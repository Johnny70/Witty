// MODULE: tests/app/tick_rate_test
// RESPONSIBILITY: Test that an animation ticks faster than normal and that both rates are sensible.
// DEPENDS ON: app/tick_rate.h
// EXPOSES: main
#include "app/tick_rate.h"
#include "check.h"

namespace {

int test_animation_ticks_faster() {
    CHECK(witty::tick_milliseconds(true) == 33u);
    CHECK(witty::tick_milliseconds(false) == 100u);
    CHECK(witty::tick_milliseconds(true) < witty::tick_milliseconds(false));
    return 0;
}

int test_animation_is_at_least_25_pictures_a_second() {
    CHECK(1000u / witty::tick_milliseconds(true) >= 25u);
    return 0;
}

}  // namespace

int main() {
    int failures = test_animation_ticks_faster() + test_animation_is_at_least_25_pictures_a_second();
    return failures == 0 ? 0 : 1;
}
