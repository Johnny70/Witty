// MODULE: render/retro_painter
// RESPONSIBILITY: Draw a scene like an old CRT screen: glowing text, scanlines, vignette, a slow wobble, flicker and a rolling band.
// DEPENDS ON: render/frame_painter.h, render/render_layer.h, render/retro_motion.h, Direct2D (blur effect)
// EXPOSES: RetroPainter
#pragma once

#include <d2d1_1.h>
#include <wrl/client.h>

#include "render/dwrite_font.h"
#include "render/frame_painter.h"
#include "render/image_bitmap_cache.h"
#include "render/render_layer.h"

namespace witty {

class RetroPainter {
public:
    // Same contract as paint_scene; the motion follows scene.effect_time_ms.
    HRESULT paint(ID2D1DeviceContext* context, const DwriteFont& font, const SceneView& scene,
                  ImageBitmapCache& images);

    // Forgets the GPU objects (the device is gone).
    void clear();

private:
    HRESULT ensure_glow(ID2D1DeviceContext* context);

    RenderLayer layer_;                         // the flat picture with tab bar, drawn first
    Microsoft::WRL::ComPtr<ID2D1Effect> glow_;  // layer_ blurred
};

}  // namespace witty
