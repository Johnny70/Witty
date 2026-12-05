// MODULE: render/frame_painter
// RESPONSIBILITY: Draw one terminal frame (cells, selection, cursor) with Direct2D/DirectWrite.
// DEPENDS ON: render/dwrite_font.h, render/color_resolver.h, render/scene_view.h
// EXPOSES: paint_panes, paint_scene
#pragma once

#include <d2d1_1.h>

#include <cstdint>
#include <string>
#include <vector>

#include "render/dwrite_font.h"
#include "render/image_bitmap_cache.h"
#include "render/painter.h"
#include "render/scene_view.h"

namespace witty {

// Draws every pane (and the focus border) with `painter`; the caller owns BeginDraw and EndDraw.
void paint_panes(const Painter& painter, ImageBitmapCache& images, const SceneView& scene);

// Draws the whole scene between BeginDraw and EndDraw. Returns EndDraw's HRESULT
// (D2DERR_RECREATE_TARGET means the device must be recreated).
// ASCII text is drawn in runs, other characters one cell at a time. Wide characters are
// not supported yet.
HRESULT paint_scene(ID2D1DeviceContext* context, const DwriteFont& font, const SceneView& scene,
                    ImageBitmapCache& images);

}  // namespace witty
