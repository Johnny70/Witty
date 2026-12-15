// MODULE: render/gl_scene_painter
// RESPONSIBILITY: Turn a SceneView into quads for a GlBatch: panes (images, cell backgrounds, text, decorations, cursor, focus border) and the tab bar.
// DEPENDS ON: render/gl_batch.h, render/gl_atlas.h, render/gl_images.h, render/scene_view.h, render/glyph_source.h
// EXPOSES: emit_scene_gl, emit_tab_bar_gl
#pragma once

#include "render/gl_atlas.h"
#include "render/gl_batch.h"
#include "render/gl_images.h"
#include "render/glyph_source.h"
#include "render/scene_view.h"

namespace witty {

// The window color, every pane and the tab bar, in the order the software painter draws them.
// Returns false when the glyph atlas ran full: reset it and call again.
bool emit_scene_gl(GlBatch& batch, GlyphAtlas& atlas, GlImageCache& images, GlyphSource& font, float width, float height,
                   const SceneView& scene);

// Only the tab bar (the crawl look draws it flat over the tilted picture).
bool emit_tab_bar_gl(GlBatch& batch, GlyphAtlas& atlas, GlyphSource& font, const SceneView& scene);

}  // namespace witty
