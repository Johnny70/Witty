// MODULE: tests/vt/tab_stops_test
// RESPONSIBILITY: Test the TabStops column set.
// DEPENDS ON: vt/tab_stops.h
// EXPOSES: main
#include "check.h"
#include "vt/tab_stops.h"

namespace {

int test_default_stops_every_eight_columns() {
    witty::TabStops stops(20);
    CHECK(stops.next_after(0) == 8);
    CHECK(stops.next_after(7) == 8);
    CHECK(stops.next_after(8) == 16);
    CHECK(stops.next_after(16) == 19);
    return 0;
}

int test_previous_before() {
    witty::TabStops stops(20);
    CHECK(stops.previous_before(19) == 16);
    CHECK(stops.previous_before(16) == 8);
    CHECK(stops.previous_before(8) == 0);
    CHECK(stops.previous_before(0) == 0);
    return 0;
}

int test_set_and_clear() {
    witty::TabStops stops(20);
    stops.set(3);
    CHECK(stops.next_after(0) == 3);
    stops.clear(3);
    CHECK(stops.next_after(0) == 8);
    stops.clear(8);
    CHECK(stops.next_after(0) == 16);
    stops.set(-1);
    stops.set(99);
    CHECK(stops.next_after(16) == 19);
    return 0;
}

int test_clear_all_and_reset() {
    witty::TabStops stops(20);
    stops.clear_all();
    CHECK(stops.next_after(0) == 19);
    CHECK(stops.previous_before(19) == 0);
    stops.reset_to_defaults();
    CHECK(stops.next_after(0) == 8);
    return 0;
}

int test_resize_keeps_custom_stops_and_adds_defaults() {
    witty::TabStops stops(10);
    stops.clear_all();
    stops.set(4);
    stops.resize(20);
    CHECK(stops.next_after(0) == 4);
    CHECK(stops.next_after(4) == 16);
    stops.resize(3);
    CHECK(stops.next_after(0) == 2);
    return 0;
}

}  // namespace

int main() {
    int failures = test_default_stops_every_eight_columns() + test_previous_before() +
                   test_set_and_clear() + test_clear_all_and_reset() +
                   test_resize_keeps_custom_stops_and_adds_defaults();
    return failures == 0 ? 0 : 1;
}
