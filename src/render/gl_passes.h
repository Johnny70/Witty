// MODULE: render/gl_passes
// RESPONSIBILITY: The full-screen passes of the screen effects on the GPU: glow blur, the retro/crt composite and the tilted crawl.
// DEPENDS ON: render/gl_api.h, render/gl_target.h, render/scene_view.h
// EXPOSES: GlPasses
#pragma once

#include <string>

#include "render/gl_api.h"
#include "render/gl_target.h"
#include "render/scene_view.h"

namespace witty {

class GlPasses {
public:
    explicit GlPasses(const GlApi& gl) : gl_(gl) {}
    ~GlPasses();
    GlPasses(const GlPasses&) = delete;
    GlPasses& operator=(const GlPasses&) = delete;

    // Compiles the programs. False with the reason in `error`.
    bool create(std::string& error);

    // `scratch` and `glow` receive the blurred copy of `picture`; the retro or crt look of `scene` is drawn into `output`.
    void retro(const GlTarget& picture, GlTarget& scratch, GlTarget& glow, GlTarget& output, const SceneView& scene);
    // The flat `layer` tilted away over what `output` already shows (sky and stars).
    void crawl(const GlTarget& layer, GlTarget& output, const SceneView& scene);

private:
    void draw_fullscreen(GLuint program);
    GLint uniform(GLuint program, const char* name) const;
    void bind_unit(int unit, GLuint texture) const;

    const GlApi& gl_;
    GLuint blur_program_ = 0;
    GLuint retro_program_ = 0;
    GLuint crawl_program_ = 0;
    GLuint empty_vertex_array_ = 0;
};

}  // namespace witty
