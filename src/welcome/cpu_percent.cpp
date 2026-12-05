// MODULE: welcome/cpu_percent
// RESPONSIBILITY: Implementation of cpu_percent_from_ticks.
// DEPENDS ON: welcome/cpu_percent.h
// EXPOSES: see cpu_percent.h
#include "welcome/cpu_percent.h"

namespace witty {

int cpu_percent_from_ticks(std::uint64_t idle_before, std::uint64_t total_before, std::uint64_t idle_after,
                           std::uint64_t total_after) {
    if (total_after <= total_before || idle_after < idle_before) {
        return -1;
    }
    std::uint64_t total_delta = total_after - total_before;
    std::uint64_t idle_delta = idle_after - idle_before;
    if (idle_delta > total_delta) {
        return -1;
    }
    return static_cast<int>((total_delta - idle_delta) * 100 / total_delta);
}

}  // namespace witty
