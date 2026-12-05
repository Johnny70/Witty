// MODULE: welcome/system_stats
// RESPONSIBILITY: Implementation of read_system_facts.
// DEPENDS ON: welcome/system_stats.h, welcome/cpu_percent.h, welcome/gpu_load.h, log/log.h
// EXPOSES: see system_stats.h
#include "welcome/system_stats.h"

#include <windows.h>

#include <string>

#include "log/log.h"
#include "welcome/cpu_percent.h"
#include "welcome/gpu_load.h"

namespace witty {

namespace {

constexpr unsigned kSampleIntervalMilliseconds = 250;
constexpr std::uint64_t kBytesPerMegabyte = 1024 * 1024;

std::uint64_t ticks_of(const FILETIME& time) {
    return (static_cast<std::uint64_t>(time.dwHighDateTime) << 32) | time.dwLowDateTime;
}

// Kernel time includes the idle time, so total = kernel + user.
bool read_cpu_ticks(std::uint64_t& idle, std::uint64_t& total) {
    FILETIME idle_time;
    FILETIME kernel_time;
    FILETIME user_time;
    if (GetSystemTimes(&idle_time, &kernel_time, &user_time) == 0) {
        log_error("system_stats", "GetSystemTimes failed, error " + std::to_string(GetLastError()));
        return false;
    }
    idle = ticks_of(idle_time);
    total = ticks_of(kernel_time) + ticks_of(user_time);
    return true;
}

}  // namespace

void read_system_facts(WelcomeFacts& facts) {
    MEMORYSTATUSEX memory = {};
    memory.dwLength = sizeof(memory);
    if (GlobalMemoryStatusEx(&memory) != 0) {
        facts.ram_total_megabytes = memory.ullTotalPhys / kBytesPerMegabyte;
        facts.ram_used_megabytes = (memory.ullTotalPhys - memory.ullAvailPhys) / kBytesPerMegabyte;
    } else {
        log_error("system_stats", "GlobalMemoryStatusEx failed, error " + std::to_string(GetLastError()));
    }
    std::uint64_t idle_before = 0;
    std::uint64_t total_before = 0;
    bool first_sample = read_cpu_ticks(idle_before, total_before);
    // The GPU measurement sleeps for the interval, so both rates cover the same time. When it fails
    // early, the rest of the interval is waited here so the CPU sample is still long enough.
    ULONGLONG started = GetTickCount64();
    facts.gpu_percent = measure_gpu_percent(kSampleIntervalMilliseconds);
    ULONGLONG elapsed = GetTickCount64() - started;
    if (elapsed < kSampleIntervalMilliseconds) {
        Sleep(static_cast<DWORD>(kSampleIntervalMilliseconds - elapsed));
    }
    std::uint64_t idle_after = 0;
    std::uint64_t total_after = 0;
    if (first_sample && read_cpu_ticks(idle_after, total_after)) {
        facts.cpu_percent = cpu_percent_from_ticks(idle_before, total_before, idle_after, total_after);
    }
}

}  // namespace witty
