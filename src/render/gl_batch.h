// MODULE: render/gl_batch
// RESPONSIBILITY: Collects the rectangles, glyphs and images of one frame as quads in draw order and draws them with as few GL calls as possible.
// DEPENDS ON: render/gl_api.h, render/gl_atlas.h, render/color_f.h
// EXPOSES: GlBatch
#pragma once

#include <cstdint>
#include <vector>

#include "render/color_f.h"
#include "render/gl_api.h"
#include "render/gl_atlas.h"

namespace witty {

class GlBatch {
public:
    GlBatch(const GlApi& gl, GlyphAtlas& atlas) : gl_(gl), atlas_(atlas) {}
    ~GlBatch();
    GlBatch(const GlBatch&) = delete;
    GlBatch& operator=(const GlBatch&) = delete;

    bool create(GLuint program);  // the "quad" program of gl_shaders

    void clear();
    // Drawing is limited to the rectangle until clear_clip (pixels from the top left, right and bottom exclusive).
    void set_clip(int left, int top, int right, int bottom);
    void clear_clip();

    // Edges are rounded to whole pixels, like PixelCanvas::fill_rect.
    void fill_rect(float left, float top, float right, float bottom, const ColorF& color);
    // `glyph` has its pen origin at (origin_x, origin_y); the alpha of `color` scales the coverage.
    void glyph(float origin_x, float origin_y, const AtlasGlyph& glyph, const ColorF& color);
    // A premultiplied RGBA texture; (u0, v0) is the top left of the part shown, (u1, v1) the bottom right.
    void image(GLuint texture, float left, float top, float right, float bottom, float u0, float v0, float u1, float v1);

    // Draws everything collected into the framebuffer bound at the moment, `width` x `height` pixels.
    void draw(int width, int height);

private:
    struct Vertex {
        float x;
        float y;
        float u;
        float v;
        std::uint8_t rgba[4];
    };
    struct Command {
        GLuint texture;  // 0 = the glyph atlas
        bool clipped;
        int clip[4];  // left, top, right, bottom
        std::size_t first_quad;
        std::size_t quad_count;
    };

    void add_quad(GLuint texture, float left, float top, float right, float bottom, float u0, float v0, float u1,
                  float v1, const ColorF& color);
    void ensure_indices(std::size_t quads);

    const GlApi& gl_;
    GlyphAtlas& atlas_;
    GLuint program_ = 0;
    GLuint vertex_array_ = 0;
    GLuint vertex_buffer_ = 0;
    GLuint index_buffer_ = 0;
    std::size_t index_capacity_quads_ = 0;
    GLint size_location_ = -1;
    GLint texture_location_ = -1;
    GLint image_location_ = -1;
    std::vector<Vertex> vertices_;
    std::vector<Command> commands_;
    bool clip_on_ = false;
    int clip_[4] = {0, 0, 0, 0};
};

}  // namespace witty
