// MODULE: render/color_f
// RESPONSIBILITY: The floating point RGBA color type of the renderers: D2D1_COLOR_F on Windows, an equal struct elsewhere.
// DEPENDS ON: Direct2D (Windows only)
// EXPOSES: ColorF, make_color_f
#pragma once

#ifdef _WIN32
#include <d2d1.h>
#endif

namespace witty {

#ifdef _WIN32
using ColorF = D2D1_COLOR_F;
#else
struct ColorF {
    float r;
    float g;
    float b;
    float a;
};
#endif

inline ColorF make_color_f(float red, float green, float blue, float alpha) {
    ColorF color = {};
    color.r = red;
    color.g = green;
    color.b = blue;
    color.a = alpha;
    return color;
}

}  // namespace witty
