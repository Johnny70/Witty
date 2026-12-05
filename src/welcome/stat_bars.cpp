// MODULE: welcome/stat_bars
// RESPONSIBILITY: Implementation of the usage bars.
// DEPENDS ON: welcome/stat_bars.h, welcome/terminal_text.h
// EXPOSES: see stat_bars.h
#include "welcome/stat_bars.h"

#include "welcome/terminal_text.h"

namespace witty {

namespace {

constexpr int kLabelColumns = 4;
constexpr Rgb kEmptyCellColor = {55, 60, 75};
constexpr Rgb kLabelColor = {170, 180, 200};
constexpr const char* kBarCell = "\xE2\x96\x88";  // full block
constexpr std::uint64_t kMegabytesPerGigabyte = 1024;

}  // namespace

std::string percent_text(int percent) {
    if (percent < 0) {
        return "n/a";
    }
    return std::to_string(percent > 100 ? 100 : percent) + "%";
}

std::string memory_text(std::uint64_t used_megabytes, std::uint64_t total_megabytes) {
    if (total_megabytes == 0) {
        return "n/a";
    }
    std::uint64_t used_tenths = (used_megabytes * 10 + kMegabytesPerGigabyte / 2) / kMegabytesPerGigabyte;
    std::uint64_t total_gigabytes = (total_megabytes + kMegabytesPerGigabyte / 2) / kMegabytesPerGigabyte;
    return std::to_string(used_tenths / 10) + "." + std::to_string(used_tenths % 10) + " / " +
           std::to_string(total_gigabytes) + " GB";
}

std::string stat_bar_line(const std::string& label, int percent, const std::string& detail, int bar_width) {
    int clamped = percent > 100 ? 100 : percent;
    int filled = clamped < 0 ? 0 : clamped * bar_width / 100;
    std::string line = foreground_code(kLabelColor) + pad_to_columns(label, kLabelColumns) + kResetCode;
    for (int cell = 0; cell < bar_width; ++cell) {
        if (cell < filled) {
            double position = bar_width > 1 ? static_cast<double>(cell) / static_cast<double>(bar_width - 1) : 0.0;
            line += foreground_code(gradient_color(position)) + kBarCell;
        } else {
            line += foreground_code(kEmptyCellColor) + kBarCell;
        }
    }
    return line + kResetCode + " " + detail;
}

}  // namespace witty
