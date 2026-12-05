// MODULE: welcome/cpu_percent
// RESPONSIBILITY: CPU load in percent from two samples of idle and total system time.
// DEPENDS ON: standard library
// EXPOSES: cpu_percent_from_ticks
#pragma once

#include <cstdint>

namespace witty {

// CPU load between two samples of the system times: busy = total - idle, over the same interval.
// Returns -1 when no time passed between the samples (total did not grow) or a counter went backwards.
int cpu_percent_from_ticks(std::uint64_t idle_before, std::uint64_t total_before, std::uint64_t idle_after,
                           std::uint64_t total_after);

}  // namespace witty
