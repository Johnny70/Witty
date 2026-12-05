// MODULE: render/software_retro_effect
// RESPONSIBILITY: Turn a finished flat picture into the old-CRT look: glow, scanlines, vignette, wobble, flicker, rolling band.
// DEPENDS ON: render/pixel_canvas.h, render/scene_view.h, render/retro_motion.h
// EXPOSES: apply_retro_effect
#pragma once

#include "render/pixel_canvas.h"
#include "render/scene_view.h"

namespace witty {

// `canvas` holds the flat scene and is changed in place. Theme effect Crt is the calm look (no wobble, flicker
// or band); Retro moves with scene.effect_time_ms. The same canvas, scene and time give the same pixels.
void apply_retro_effect(PixelCanvas& canvas, const SceneView& scene);

}  // namespace witty
