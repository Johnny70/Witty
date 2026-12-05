// MODULE: welcome/welcome_usage
// RESPONSIBILITY: Implementation of usage_lines and usage_overwrite_text.
// DEPENDS ON: welcome/welcome_usage.h, welcome/stat_bars.h
// EXPOSES: see welcome_usage.h
#include "welcome/welcome_usage.h"

#include "welcome/stat_bars.h"

namespace witty {

std::vector<std::string> usage_lines(const WelcomeFacts& facts) {
    int ram_percent = facts.ram_total_megabytes == 0
                          ? -1
                          : static_cast<int>(facts.ram_used_megabytes * 100 / facts.ram_total_megabytes);
    std::string ram_detail = memory_text(facts.ram_used_megabytes, facts.ram_total_megabytes);
    return {stat_bar_line("CPU", facts.cpu_percent, percent_text(facts.cpu_percent), kBarWidth),
            stat_bar_line("RAM", ram_percent, ram_detail, kBarWidth),
            stat_bar_line("GPU", facts.gpu_percent, percent_text(facts.gpu_percent), kBarWidth)};
}

std::string usage_overwrite_text(int window_row, int column, const WelcomeFacts& facts) {
    std::vector<std::string> lines = usage_lines(facts);
    std::string text = "\x1b" "7";  // save the cursor (DECSC)
    for (size_t index = 0; index < lines.size(); ++index) {
        text += "\x1b[" + std::to_string(window_row + static_cast<int>(index) + 1) + ";" + std::to_string(column + 1) + "H";
        text += lines[index] + "\x1b[K";
    }
    return text + "\x1b" "8";  // restore the cursor (DECRC)
}

}  // namespace witty
