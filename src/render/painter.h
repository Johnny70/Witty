// MODULE: render/painter
// RESPONSIBILITY: The drawing objects shared by the painters of one frame.
// DEPENDS ON: Direct2D, render/dwrite_font.h
// EXPOSES: Painter
#pragma once

#include <d2d1_1.h>

#include "render/dwrite_font.h"

namespace witty {

struct Painter {
    ID2D1DeviceContext* context;
    ID2D1SolidColorBrush* brush;
    const DwriteFont* font;
};

}  // namespace witty
