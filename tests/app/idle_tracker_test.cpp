// MODULE: tests/app/idle_tracker_test
// RESPONSIBILITY: Check when the screensaver starts and that activity stops it.
// DEPENDS ON: app/idle_tracker.h
// EXPOSES: main
#include "app/idle_tracker.h"
#include "check.h"

namespace {

constexpr std::uint64_t kMinute = 60000;

int test_off_never_idles() {
    witty::IdleTracker tracker;
    CHECK(!tracker.is_idle(100 * kMinute));
    return 0;
}

int test_idle_after_the_set_minutes() {
    witty::IdleTracker tracker;
    tracker.set_minutes(5);
    tracker.note_activity(10 * kMinute);
    CHECK(!tracker.is_idle(10 * kMinute + 5 * kMinute - 1));
    CHECK(tracker.is_idle(10 * kMinute + 5 * kMinute));
    return 0;
}

int test_activity_reports_running_saver_and_stops_it() {
    witty::IdleTracker tracker;
    tracker.set_minutes(1);
    tracker.note_activity(0);
    CHECK(!tracker.note_activity(kMinute - 1));  // saver was not running
    CHECK(tracker.is_idle(2 * kMinute));
    CHECK(tracker.note_activity(2 * kMinute));  // saver was running: swallow this input
    CHECK(!tracker.is_idle(2 * kMinute + 1));
    return 0;
}

}  // namespace

int main() {
    int failures = test_off_never_idles() + test_idle_after_the_set_minutes() +
                   test_activity_reports_running_saver_and_stops_it();
    return failures == 0 ? 0 : 1;
}
