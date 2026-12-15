// MODULE: render/gl_rain
// RESPONSIBILITY: The Matrix rain screensaver as quads: the picture dimmed, falling glyphs that move smoothly pixel by pixel.
// DEPENDS ON: render/gl_batch.h, render/gl_atlas.h, render/glyph_source.h
// EXPOSES: emit_rain_gl
#pragma once

#include <cstdint>

#include "render/gl_atlas.h"
#include "render/gl_batch.h"
#include "render/glyph_source.h"

namespace witty {

// Clears `batch`, then adds the dimming layer and every glyph of every column for `time_ms`.
// Returns false when the glyph atlas ran full (reset it and call again).
bool emit_rain_gl(GlBatch& batch, GlyphAtlas& atlas, GlyphSource& font, int width, int height, std::uint64_t time_ms);

}  // namespace witty
