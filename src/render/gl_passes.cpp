// MODULE: render/gl_passes
// RESPONSIBILITY: Implementation of GlPasses.
// DEPENDS ON: render/gl_passes.h, render/gl_shader.h, render/gl_shaders.h, render/retro_motion.h, render/crawl_geometry.h,
//             render/color_resolver.h
// EXPOSES: see gl_passes.h
#include "render/gl_passes.h"

#include <cmath>

#include "render/color_resolver.h"
#include "render/crawl_geometry.h"
#include "render/gl_shader.h"
#include "render/gl_shaders.h"
#include "render/retro_motion.h"

namespace witty {

namespace {

constexpr float kCrawlFadeShare = 0.1f;  // how much of the picture below the far edge fades out

}  // namespace

GlPasses::~GlPasses() {
    for (GLuint program : {blur_program_, retro_program_, crawl_program_}) {
        if (program != 0) {
            gl_.glDeleteProgram(program);
        }
    }
    if (empty_vertex_array_ != 0) {
        gl_.glDeleteVertexArrays(1, &empty_vertex_array_);
    }
}

bool GlPasses::create(std::string& error) {
    blur_program_ = build_gl_program(gl_, kFullscreenVertex, kBlurFragment, error);
    if (blur_program_ == 0) {
        error = "blur: " + error;
        return false;
    }
    retro_program_ = build_gl_program(gl_, kFullscreenVertex, kRetroFragment, error);
    if (retro_program_ == 0) {
        error = "retro: " + error;
        return false;
    }
    crawl_program_ = build_gl_program(gl_, kFullscreenVertex, kCrawlFragment, error);
    if (crawl_program_ == 0) {
        error = "crawl: " + error;
        return false;
    }
    gl_.glGenVertexArrays(1, &empty_vertex_array_);
    return true;
}

GLint GlPasses::uniform(GLuint program, const char* name) const { return gl_.glGetUniformLocation(program, name); }

void GlPasses::bind_unit(int unit, GLuint texture) const {
    gl_.glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(unit));
    gl_.glBindTexture(GL_TEXTURE_2D, texture);
}

void GlPasses::draw_fullscreen(GLuint program) {
    gl_.glUseProgram(program);
    gl_.glBindVertexArray(empty_vertex_array_);
    gl_.glDrawArrays(GL_TRIANGLES, 0, 3);
    gl_.glBindVertexArray(0);
}

void GlPasses::retro(const GlTarget& picture, GlTarget& scratch, GlTarget& glow, GlTarget& output, const SceneView& scene) {
    gl_.glDisable(GL_BLEND);
    // The glow: a horizontal then a vertical triangle blur of the picture.
    scratch.bind();
    bind_unit(0, picture.texture());
    gl_.glUseProgram(blur_program_);
    gl_.glUniform1i(uniform(blur_program_, "u_source"), 0);
    gl_.glUniform2i(uniform(blur_program_, "u_direction"), 1, 0);
    draw_fullscreen(blur_program_);
    glow.bind();
    bind_unit(0, scratch.texture());
    gl_.glUniform2i(uniform(blur_program_, "u_direction"), 0, 1);
    draw_fullscreen(blur_program_);

    bool calm = scene.theme.effect == ScreenEffect::Crt;
    RetroMotion motion = calm ? RetroMotion{} : retro_motion(scene.effect_time_ms);
    ColorF outside = color_from_rgb(outer_color(scene.theme));
    output.bind();
    bind_unit(0, picture.texture());
    bind_unit(1, glow.texture());
    gl_.glUseProgram(retro_program_);
    gl_.glUniform1i(uniform(retro_program_, "u_picture"), 0);
    gl_.glUniform1i(uniform(retro_program_, "u_glow"), 1);
    gl_.glUniform3f(uniform(retro_program_, "u_outside"), outside.r, outside.g, outside.b);
    gl_.glUniform2i(uniform(retro_program_, "u_shift"), static_cast<int>(std::lround(motion.shift_x)),
                    static_cast<int>(std::lround(motion.shift_y)));
    gl_.glUniform1f(uniform(retro_program_, "u_strength"), static_cast<float>(scene.theme.effect_strength) / 100.0f);
    gl_.glUniform1f(uniform(retro_program_, "u_calm"), calm ? 1.0f : 0.0f);
    gl_.glUniform1f(uniform(retro_program_, "u_flicker"), motion.flicker_alpha);
    gl_.glUniform1f(uniform(retro_program_, "u_band_position"), motion.band_position);
    draw_fullscreen(retro_program_);
    bind_unit(0, 0);
    bind_unit(1, 0);
    gl_.glActiveTexture(GL_TEXTURE0);
}

void GlPasses::crawl(const GlTarget& layer, GlTarget& output, const SceneView& scene) {
    float tilt = kNormalCrawlTilt * static_cast<float>(scene.theme.effect_strength) / 100.0f;
    output.bind();
    gl_.glEnable(GL_BLEND);
    gl_.glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    bind_unit(0, layer.texture());
    gl_.glUseProgram(crawl_program_);
    gl_.glUniform1i(uniform(crawl_program_, "u_layer"), 0);
    gl_.glUniform1f(uniform(crawl_program_, "u_depth"), kCrawlDepth);
    gl_.glUniform1f(uniform(crawl_program_, "u_far_share"), kFarEdgeShare);
    gl_.glUniform1f(uniform(crawl_program_, "u_far_edge"), crawl_far_edge_y(static_cast<float>(output.height()), tilt));
    gl_.glUniform1f(uniform(crawl_program_, "u_tilt"), tilt);
    gl_.glUniform1f(uniform(crawl_program_, "u_fade_share"), kCrawlFadeShare);
    draw_fullscreen(crawl_program_);
    bind_unit(0, 0);
}

}  // namespace witty
