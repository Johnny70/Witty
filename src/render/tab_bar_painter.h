// MODULE: render/tab_bar_painter
// RESPONSIBILITY: Draw the tab bar strip at the top of the window.
// DEPENDS ON: render/frame_painter.h, render/dwrite_font.h, layout/tab_bar_geometry.h
// EXPOSES: paint_tab_bar
#pragma once

#include <d2d1_1.h>

#include "render/dwrite_font.h"
#include "render/frame_painter.h"

namespace witty {

// Must be called between BeginDraw and EndDraw with the identity transform.
void paint_tab_bar(ID2D1DeviceContext* context, ID2D1SolidColorBrush* brush,
                   const DwriteFont& font, const SceneView& scene);

}  // namespace witty
