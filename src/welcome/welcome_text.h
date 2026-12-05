// MODULE: welcome/welcome_text
// RESPONSIBILITY: The text of the welcome screen for a given terminal width (wide: two columns with a logo margin; narrow: stacked).
// DEPENDS ON: welcome/welcome_facts.h, welcome/pixel_art.h, welcome/terminal_text.h
// EXPOSES: kWideMinimumColumns, kLogoColumns, kLogoRows, kRightColumnStart, WelcomeScreen, welcome_has_logo_margin, build_welcome_screen, build_welcome_text
#pragma once

#include <string>

#include "welcome/welcome_facts.h"

namespace witty {

// From this many columns the screen has two columns and leaves room for the logo image on the left.
inline constexpr int kWideMinimumColumns = 100;
inline constexpr int kLogoColumns = 18;
inline constexpr int kLogoRows = 9;
// 0-based column of the invader and the usage bars in the wide screen.
inline constexpr int kRightColumnStart = 70;

// The screen text and where its usage bars are, so they can be redrawn in place later.
struct WelcomeScreen {
    std::string text;
    int usage_first_row;  // 0-based row of the CPU bar, counted from the first row of the text
    int usage_column;     // 0-based column where the bars start
    int end_row;          // rows between the first row and the cursor after the whole text was written
};

// True when the text keeps the top left kLogoColumns x kLogoRows cells free for the logo image.
bool welcome_has_logo_margin(int terminal_columns);

// The whole screen as terminal text: truecolor, CR LF line ends, a blank line at the end.
// The text only moves the cursor right (never over the logo margin) and never clears anything.
WelcomeScreen build_welcome_screen(const WelcomeFacts& facts);

// Just the text of build_welcome_screen.
std::string build_welcome_text(const WelcomeFacts& facts);

}  // namespace witty
