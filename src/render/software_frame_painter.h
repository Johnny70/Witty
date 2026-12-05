// MODULE: render/software_frame_painter
// RESPONSIBILITY: Draw one finished window frame on the CPU: the scene, then the screen effect of its theme, then the rain.
// DEPENDS ON: render/pixel_canvas.h, render/glyph_source.h, render/scene_view.h
// EXPOSES: paint_frame_software
#pragma once

#include "render/glyph_source.h"
#include "render/pixel_canvas.h"
#include "render/scene_view.h"

namespace witty {

// `scratch` is working space for effects that need a second picture (crawl); it may be any size.
// Same scene gives the same pixels.
void paint_frame_software(PixelCanvas& canvas, PixelCanvas& scratch, GlyphSource& font, const SceneView& scene);

}  // namespace witty
