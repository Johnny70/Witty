// MODULE: theme/tab_bar_colors
// RESPONSIBILITY: Derive the colors of the tab bar from a theme, so the bar fits dark and light themes alike.
// DEPENDS ON: theme/theme.h
// EXPOSES: TabBarColors, tab_bar_colors
#pragma once

#include "theme/theme.h"

namespace witty {

struct TabBarColors {
    Rgb bar;            // the strip behind the tabs
    Rgb inactive_tab;
    Rgb active_tab;     // the terminal background, so the active tab looks joined to the terminal
    Rgb active_text;
    Rgb inactive_text;
};

// Same theme gives the same colors. Every color is a mix of the theme's background and text color.
TabBarColors tab_bar_colors(const Theme& theme);

}  // namespace witty
