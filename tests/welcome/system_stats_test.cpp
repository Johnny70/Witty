// MODULE: tests/welcome/system_stats_test
// RESPONSIBILITY: Test that measured facts are sane (RAM is always known).
// DEPENDS ON: welcome/system_stats.h
// EXPOSES: main
#include "check.h"
#include "welcome/system_stats.h"

namespace {

int test_measured_facts_keep_columns_and_know_the_memory() {
    witty::WelcomeFacts facts;
    facts.columns = 123;
    witty::read_system_facts(facts);
    CHECK(facts.columns == 123);
    CHECK(facts.ram_total_megabytes > 0);
    CHECK(facts.ram_used_megabytes <= facts.ram_total_megabytes);
    CHECK(facts.cpu_percent >= -1 && facts.cpu_percent <= 100);
    CHECK(facts.gpu_percent >= -1);
    return 0;
}

}  // namespace

int main() {
    int failures = test_measured_facts_keep_columns_and_know_the_memory();
    return failures == 0 ? 0 : 1;
}
