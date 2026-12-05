// MODULE: app/workspace_area
// RESPONSIBILITY: The pixel rectangle the terminal panes may use inside the window.
// DEPENDS ON: layout/rect.h, theme/theme.h
// EXPOSES: workspace_area, border_padding
#pragma once

#include "layout/rect.h"
#include "theme/theme.h"

namespace witty {

// Below the tab bar, with `padding` pixels kept free on the left, right, top and bottom.
// The result is at least 1 x 1 pixel, also for a tiny window or a large padding.
// Pixels of border on each edge: `share` of the shorter side of the area (0 gives 0).
int border_padding(float share, int area_width, int area_height);

Rect workspace_area(int window_width, int window_height, int tab_bar_height, int padding);

}  // namespace witty
