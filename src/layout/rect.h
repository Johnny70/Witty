// MODULE: layout/rect
// RESPONSIBILITY: Integer pixel rectangle used for layout.
// DEPENDS ON: standard library
// EXPOSES: Rect
#pragma once

namespace witty {

struct Rect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    bool contains(int point_x, int point_y) const {
        return point_x >= x && point_x < x + width && point_y >= y && point_y < y + height;
    }
};

}  // namespace witty
