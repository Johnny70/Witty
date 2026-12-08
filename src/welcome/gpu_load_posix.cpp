// MODULE: welcome/gpu_load_posix
// RESPONSIBILITY: GPU load on Linux: the amdgpu counter gpu_busy_percent in sysfs, else `nvidia-smi` when it is installed; -1 when neither answers.
// DEPENDS ON: welcome/gpu_load.h
// EXPOSES: see gpu_load.h
#include "welcome/gpu_load.h"

#include <glob.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

namespace witty {

namespace {

int percent_from_text(const std::string& text) {
    char* end = nullptr;
    long value = std::strtol(text.c_str(), &end, 10);
    return end != text.c_str() && value >= 0 && value <= 100 ? static_cast<int>(value) : -1;
}

int amdgpu_percent() {
    glob_t found = {};
    int result = -1;
    if (glob("/sys/class/drm/card[0-9]*/device/gpu_busy_percent", 0, nullptr, &found) == 0) {
        for (size_t index = 0; index < found.gl_pathc && result < 0; ++index) {
            std::ifstream file(found.gl_pathv[index]);
            std::string text;
            if (std::getline(file, text)) {
                result = percent_from_text(text);
            }
        }
    }
    globfree(&found);
    return result;
}

int nvidia_percent() {
    // Only fixed text goes to the shell. The highest value of all GPUs counts, like the 3D engine on Windows.
    FILE* pipe = popen("nvidia-smi --query-gpu=utilization.gpu --format=csv,noheader,nounits 2>/dev/null", "r");
    if (pipe == nullptr) {
        return -1;
    }
    int best = -1;
    char line[64];
    while (std::fgets(line, sizeof(line), pipe) != nullptr) {
        best = std::max(best, percent_from_text(line));
    }
    pclose(pipe);
    return best;
}

}  // namespace

int measure_gpu_percent(unsigned) {
    int amd = amdgpu_percent();
    return amd >= 0 ? amd : nvidia_percent();
}

}  // namespace witty
