// MODULE: app/workspace_area
// RESPONSIBILITY: Implementation of workspace_area.
// DEPENDS ON: app/workspace_area.h
// EXPOSES: see workspace_area.h
#include "app/workspace_area.h"

#include <algorithm>

namespace witty {

int border_padding(float share, int area_width, int area_height) {
    if (share <= 0.0f) {
        return 0;
    }
    return static_cast<int>(share * static_cast<float>(std::min(area_width, area_height)));
}

Rect workspace_area(int window_width, int window_height, int tab_bar_height, int padding) {
    int width = std::max(1, window_width - 2 * padding);
    int height = std::max(1, window_height - tab_bar_height - 2 * padding);
    return Rect{padding, tab_bar_height + padding, width, height};
}

}  // namespace witty
