// MODULE: render/gl_atlas
// RESPONSIBILITY: One GPU texture holding the coverage bitmaps of every glyph drawn so far (shelf packed), plus a solid white texel for plain rectangles.
// DEPENDS ON: render/gl_api.h, render/glyph_source.h
// EXPOSES: AtlasGlyph, GlyphAtlas
#pragma once

#include <cstdint>
#include <map>
#include <utility>

#include "render/gl_api.h"
#include "render/glyph_source.h"

namespace witty {

struct AtlasGlyph {
    bool empty = true;  // the font has nothing to draw for it
    int width = 0;
    int height = 0;
    int left = 0;  // like GlyphBitmap: from the pen origin to the left edge
    int top = 0;   // pixels above the baseline
    float u0 = 0.0f;
    float v0 = 0.0f;
    float u1 = 0.0f;
    float v1 = 0.0f;
};

class GlyphAtlas {
public:
    explicit GlyphAtlas(const GlApi& gl) : gl_(gl) {}
    ~GlyphAtlas();
    GlyphAtlas(const GlyphAtlas&) = delete;
    GlyphAtlas& operator=(const GlyphAtlas&) = delete;

    bool create();  // needs the GL context to be current
    GLuint texture() const { return texture_; }
    // Texture coordinates inside the white block: any color times this is a solid color.
    float white_u() const { return 1.0f / static_cast<float>(kSize); }
    float white_v() const { return 1.0f / static_cast<float>(kSize); }

    // Uploads the glyph on first use. Null when the atlas is full: the caller calls reset() and draws the frame again.
    const AtlasGlyph* glyph(GlyphSource& font, char32_t codepoint, bool bold);
    // Forgets every glyph (the font changed or the atlas is full).
    void reset();
    bool full() const { return full_; }

    static constexpr int kSize = 2048;

private:
    void clear_texture();

    const GlApi& gl_;
    GLuint texture_ = 0;
    std::map<std::pair<char32_t, bool>, AtlasGlyph> glyphs_;
    int shelf_x_ = 0;
    int shelf_y_ = 0;
    int shelf_height_ = 0;
    bool full_ = false;
};

}  // namespace witty
