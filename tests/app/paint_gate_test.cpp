// MODULE: tests/app/paint_gate_test
// RESPONSIBILITY: Test when PaintGate holds back and releases painting.
// DEPENDS ON: app/paint_gate.h
// EXPOSES: main
#include "app/paint_gate.h"
#include "check.h"

namespace {

int test_not_synchronized_always_paints() {
    witty::PaintGate gate;
    CHECK(gate.allow_paint(false, 0));
    CHECK(gate.allow_paint(false, 5));
    return 0;
}

int test_synchronized_holds_until_timeout() {
    witty::PaintGate gate;
    CHECK(!gate.allow_paint(true, 10000));
    CHECK(!gate.allow_paint(true, 10000 + witty::kSynchronizedOutputTimeoutMs - 1));
    CHECK(gate.allow_paint(true, 10000 + witty::kSynchronizedOutputTimeoutMs));
    return 0;
}

int test_reset_releases_immediately_and_restarts_the_timer() {
    witty::PaintGate gate;
    CHECK(!gate.allow_paint(true, 100));
    CHECK(gate.allow_paint(false, 150));
    CHECK(!gate.allow_paint(true, 2000));
    CHECK(!gate.allow_paint(true, 2000 + witty::kSynchronizedOutputTimeoutMs - 1));
    return 0;
}

}  // namespace

int main() {
    int failures = test_not_synchronized_always_paints() + test_synchronized_holds_until_timeout() +
                   test_reset_releases_immediately_and_restarts_the_timer();
    return failures == 0 ? 0 : 1;
}
