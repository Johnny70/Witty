// MODULE: tests/welcome/cpu_percent_test
// RESPONSIBILITY: Test the CPU percent calculation.
// DEPENDS ON: welcome/cpu_percent.h
// EXPOSES: main
#include "check.h"
#include "welcome/cpu_percent.h"

namespace {

int test_cpu_percent_is_busy_share_of_the_interval() {
    CHECK(witty::cpu_percent_from_ticks(100, 200, 150, 300) == 50);  // 100 total, 50 idle
    CHECK(witty::cpu_percent_from_ticks(0, 0, 100, 100) == 0);       // all idle
    CHECK(witty::cpu_percent_from_ticks(0, 0, 0, 100) == 100);       // never idle
    return 0;
}

int test_cpu_percent_is_unknown_for_bad_samples() {
    CHECK(witty::cpu_percent_from_ticks(10, 100, 20, 100) == -1);  // no time passed
    CHECK(witty::cpu_percent_from_ticks(10, 100, 5, 200) == -1);   // idle went backwards
    CHECK(witty::cpu_percent_from_ticks(10, 100, 20, 50) == -1);   // total went backwards
    return 0;
}

}  // namespace

int main() {
    int failures = test_cpu_percent_is_busy_share_of_the_interval() + test_cpu_percent_is_unknown_for_bad_samples();
    return failures == 0 ? 0 : 1;
}
