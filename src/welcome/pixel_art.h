// MODULE: welcome/pixel_art
// RESPONSIBILITY: The "Witty" title and the space invader of the welcome screen, drawn with colored block characters.
// DEPENDS ON: welcome/terminal_text.h
// EXPOSES: kTitleColumns, kTitleRows, kInvaderColumns, kInvaderRows, title_art, invader_art
#pragma once

#include <string>
#include <vector>

namespace witty {

inline constexpr int kTitleColumns = 48;
inline constexpr int kTitleRows = 5;
inline constexpr int kInvaderColumns = 22;
inline constexpr int kInvaderRows = 8;

// kTitleRows lines, each kTitleColumns wide on screen, colored along a gradient from left to right.
std::vector<std::string> title_art();

// kInvaderRows lines, each kInvaderColumns wide on screen, colored along a gradient from top left to bottom right.
std::vector<std::string> invader_art();

}  // namespace witty
