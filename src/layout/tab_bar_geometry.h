// MODULE: layout/tab_bar_geometry
// RESPONSIBILITY: Size of the tab bar and of each tab in it (shared by painting and mouse hit test).
// DEPENDS ON: standard library
// EXPOSES: kTabWidthCells, kTabCloseCells, tab_bar_height_pixels, tab_width_pixels, tab_index_at,
//          tab_close_hit
#pragma once

#include <cmath>

namespace witty {

constexpr int kTabWidthCells = 14;
constexpr int kTabBarPaddingPixels = 8;
constexpr int kTabCloseCells = 2;  // the close button is this many cells wide, at the right end of a tab

inline int tab_bar_height_pixels(float cell_height) {
    return static_cast<int>(std::ceil(cell_height)) + kTabBarPaddingPixels;
}

inline float tab_width_pixels(float cell_width) {
    return cell_width * static_cast<float>(kTabWidthCells);
}

// Index of the tab under `x`, or -1 when `x` is left of the bar or right of the last tab.
inline int tab_index_at(int x, float cell_width, int tab_count) {
    if (x < 0) {
        return -1;
    }
    int index = static_cast<int>(static_cast<float>(x) / tab_width_pixels(cell_width));
    return index < tab_count ? index : -1;
}

// True when `x` is on the close button of the tab at `tab_index`.
inline bool tab_close_hit(int x, float cell_width, int tab_index) {
    float tab_right = static_cast<float>(tab_index + 1) * tab_width_pixels(cell_width);
    float close_left = tab_right - static_cast<float>(kTabCloseCells) * cell_width;
    return static_cast<float>(x) >= close_left && static_cast<float>(x) < tab_right;
}

}  // namespace witty
