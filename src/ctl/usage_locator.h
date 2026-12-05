// MODULE: ctl/usage_locator
// RESPONSIBILITY: Find the CPU/RAM/GPU bars of the welcome screen in the visible part of a console.
// DEPENDS ON: Win32
// EXPOSES: find_usage_window_row
#pragma once

#include <windows.h>

#include <optional>

namespace witty {

// Looks through the visible rows of the console behind `output` for the three consecutive rows that start
// with "CPU", "RAM" and "GPU" at `column` (0-based). Returns the window row (0-based, from the top of the
// visible window) of the CPU row, or nullopt when the bars are not visible (scrolled away, cleared, or the
// console cannot be read; the last case is logged).
std::optional<int> find_usage_window_row(HANDLE output, int column);

}  // namespace witty
