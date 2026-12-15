// MODULE: render/gl_target
// RESPONSIBILITY: An offscreen RGBA8 picture (framebuffer plus texture) the passes draw into and read from.
// DEPENDS ON: render/gl_api.h
// EXPOSES: GlTarget
#pragma once

#include "render/gl_api.h"

namespace witty {

class GlTarget {
public:
    explicit GlTarget(const GlApi& gl) : gl_(gl) {}
    ~GlTarget() { destroy(); }
    GlTarget(const GlTarget&) = delete;
    GlTarget& operator=(const GlTarget&) = delete;

    // (Re)creates the picture at this size, contents undefined. False when the framebuffer is not complete.
    bool create(int width, int height);
    void destroy();
    // Draw into it (viewport set to the whole picture).
    void bind() const;
    GLuint texture() const { return texture_; }
    GLuint framebuffer() const { return framebuffer_; }
    int width() const { return width_; }
    int height() const { return height_; }

private:
    const GlApi& gl_;
    GLuint framebuffer_ = 0;
    GLuint texture_ = 0;
    int width_ = 0;
    int height_ = 0;
};

}  // namespace witty
