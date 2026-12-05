// MODULE: render/crawl_painter
// RESPONSIBILITY: Draw a scene tilted away like the Star Wars opening crawl: panes in perspective that fade into the distance, a fixed star field behind everything, a flat tab bar.
// DEPENDS ON: render/frame_painter.h, render/render_layer.h, render/crawl_geometry.h, Direct2D (3D transform effect)
// EXPOSES: CrawlPainter
#pragma once

#include <d2d1_1.h>
#include <wrl/client.h>

#include "render/dwrite_font.h"
#include "render/frame_painter.h"
#include "render/image_bitmap_cache.h"
#include "render/render_layer.h"

namespace witty {

class CrawlPainter {
public:
    // Same contract as paint_scene: returns the HRESULT of the drawing (D2DERR_RECREATE_TARGET means the device must be recreated).
    HRESULT paint(ID2D1DeviceContext* context, const DwriteFont& font, const SceneView& scene,
                  ImageBitmapCache& images);

    // Forgets the GPU objects (the device is gone).
    void clear();

private:
    HRESULT ensure_perspective(ID2D1DeviceContext* context);

    RenderLayer layer_;                                // the flat panes, drawn first
    Microsoft::WRL::ComPtr<ID2D1Effect> perspective_;  // layer_ seen at an angle
};

}  // namespace witty
