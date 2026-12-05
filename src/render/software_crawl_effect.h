// MODULE: render/software_crawl_effect
// RESPONSIBILITY: Draw a scene tilted away like the Star Wars opening crawl on the CPU: panes in perspective that fade into the distance, fixed stars behind, a flat tab bar.
// DEPENDS ON: render/pixel_canvas.h, render/glyph_source.h, render/scene_view.h, render/crawl_geometry.h
// EXPOSES: paint_scene_crawl_software
#pragma once

#include "render/glyph_source.h"
#include "render/pixel_canvas.h"
#include "render/scene_view.h"

namespace witty {

// `layer` is scratch space for the flat picture (any size, it is resized). The same scene gives the same pixels.
void paint_scene_crawl_software(PixelCanvas& canvas, PixelCanvas& layer, GlyphSource& font, const SceneView& scene);

}  // namespace witty
