// MODULE: welcome/stat_bars
// RESPONSIBILITY: One colored usage bar line ("CPU ████░░░░ 24%") and the text of its values.
// DEPENDS ON: welcome/terminal_text.h
// EXPOSES: stat_bar_line, percent_text, memory_text
#pragma once

#include <cstdint>
#include <string>

namespace witty {

// `label` padded to 4 columns, a bar of `bar_width` cells filled to `percent` (0..100; a negative
// percent draws an empty bar), a space and `detail`. Filled cells follow the welcome gradient.
std::string stat_bar_line(const std::string& label, int percent, const std::string& detail, int bar_width);

// "24%", or "n/a" for a negative percent. Values over 100 show as 100%.
std::string percent_text(int percent);

// "7.8 / 16 GB" (used with one decimal, total rounded), or "n/a" when total is 0.
std::string memory_text(std::uint64_t used_megabytes, std::uint64_t total_megabytes);

}  // namespace witty
