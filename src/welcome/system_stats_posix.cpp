// MODULE: welcome/system_stats_posix
// RESPONSIBILITY: read_system_facts for Linux: CPU load from two samples of /proc/stat, memory from /proc/meminfo, GPU load from gpu_load_posix.cpp.
// DEPENDS ON: welcome/system_stats.h, welcome/cpu_percent.h, welcome/gpu_load.h, log/log.h
// EXPOSES: see system_stats.h
#include "welcome/system_stats.h"

#include <chrono>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>

#include "log/log.h"
#include "welcome/cpu_percent.h"
#include "welcome/gpu_load.h"

namespace witty {

namespace {

constexpr int kSampleMilliseconds = 250;

struct CpuTicks {
    std::uint64_t idle = 0;
    std::uint64_t total = 0;
    bool ok = false;
};

// The first line of /proc/stat: "cpu user nice system idle iowait irq softirq steal ...".
CpuTicks read_cpu_ticks() {
    CpuTicks ticks;
    std::ifstream file("/proc/stat");
    std::string label;
    if (!(file >> label) || label != "cpu") {
        return ticks;
    }
    std::uint64_t value = 0;
    int index = 0;
    while (index < 8 && (file >> value)) {
        ticks.total += value;
        if (index == 3 || index == 4) {
            ticks.idle += value;  // idle + iowait
        }
        ++index;
    }
    ticks.ok = index >= 4;
    return ticks;
}

// "MemTotal:  16384000 kB" -> megabytes; 0 when the line is missing.
std::uint64_t meminfo_megabytes(const std::string& text, const std::string& key) {
    size_t position = text.find(key + ":");
    if (position == std::string::npos) {
        return 0;
    }
    std::istringstream line(text.substr(position + key.size() + 1));
    std::uint64_t kilobytes = 0;
    line >> kilobytes;
    return kilobytes / 1024;
}

}  // namespace

void read_system_facts(WelcomeFacts& facts) {
    CpuTicks before = read_cpu_ticks();
    std::this_thread::sleep_for(std::chrono::milliseconds(kSampleMilliseconds));
    CpuTicks after = read_cpu_ticks();
    if (before.ok && after.ok) {
        facts.cpu_percent = cpu_percent_from_ticks(before.idle, before.total, after.idle, after.total);
    } else {
        log_error("system_stats", "cannot read /proc/stat");
    }
    facts.gpu_percent = measure_gpu_percent(kSampleMilliseconds);
    std::ifstream file("/proc/meminfo");
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string text = buffer.str();
    std::uint64_t total = meminfo_megabytes(text, "MemTotal");
    std::uint64_t available = meminfo_megabytes(text, "MemAvailable");
    if (total == 0 || available > total) {
        log_error("system_stats", "cannot read /proc/meminfo");
        return;
    }
    facts.ram_total_megabytes = total;
    facts.ram_used_megabytes = total - available;
}

}  // namespace witty
