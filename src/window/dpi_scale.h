// MODULE: window/dpi_scale
// RESPONSIBILITY: Convert sizes given for 96 dpi (100%) to pixels on a monitor with another dpi.
// DEPENDS ON: standard library
// EXPOSES: kBaseDpi, scale_for_dpi, scale_font_size_for_dpi
#pragma once

#include <cmath>

namespace witty {

constexpr int kBaseDpi = 96;

// Rounds to the nearest whole pixel. `dpi` below 1 is treated as the base dpi.
inline int scale_for_dpi(int pixels_at_base_dpi, int dpi) {
    int usable_dpi = dpi < 1 ? kBaseDpi : dpi;
    return static_cast<int>(std::lround(static_cast<double>(pixels_at_base_dpi) * usable_dpi / kBaseDpi));
}

inline float scale_font_size_for_dpi(float size_at_base_dpi, int dpi) {
    int usable_dpi = dpi < 1 ? kBaseDpi : dpi;
    return size_at_base_dpi * static_cast<float>(usable_dpi) / static_cast<float>(kBaseDpi);
}

}  // namespace witty
