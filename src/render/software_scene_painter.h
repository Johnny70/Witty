// MODULE: render/software_scene_painter
// RESPONSIBILITY: Draw a whole SceneView (window background, panes, tab bar) on a PixelCanvas.
// DEPENDS ON: render/scene_view.h, render/pixel_canvas.h, render/glyph_source.h
// EXPOSES: paint_scene_software
#pragma once

#include "render/glyph_source.h"
#include "render/pixel_canvas.h"
#include "render/scene_view.h"

namespace witty {

// The tab bar alone: background, tabs or the prompt, labels. Also used on top of the crawl.
void paint_tab_bar_software(PixelCanvas& canvas, GlyphSource& font, const SceneView& scene);

// Same scene gives the same pixels. The moving screen effects (crawl, retro, rain) are not drawn.
void paint_scene_software(PixelCanvas& canvas, GlyphSource& font, const SceneView& scene);

}  // namespace witty
