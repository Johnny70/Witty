// MODULE: welcome/welcome_usage
// RESPONSIBILITY: The three usage bar lines (CPU, RAM, GPU) and the text that redraws them at a given screen row.
// DEPENDS ON: welcome/welcome_facts.h, welcome/welcome_text.h, welcome/stat_bars.h
// EXPOSES: kBarWidth, usage_lines, usage_overwrite_text
#pragma once

#include <string>
#include <vector>

#include "welcome/welcome_facts.h"
#include "welcome/welcome_text.h"

namespace witty {

inline constexpr int kBarWidth = 12;

// Three lines: CPU, RAM, GPU, each with its bar and value.
std::vector<std::string> usage_lines(const WelcomeFacts& facts);

// Saves the cursor, writes the three bar lines at `window_row` (0-based, counted from the top of the window)
// and `column` (0-based) with absolute moves, clears the rest of each row and restores the cursor. One piece of
// text, so it can be written while a shell is using the same console.
std::string usage_overwrite_text(int window_row, int column, const WelcomeFacts& facts);

}  // namespace witty
