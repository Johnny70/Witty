// MODULE: render/gl_renderer
// RESPONSIBILITY: The Linux Renderer on OpenGL 3.3: glyph atlas, one batch of quads per frame, effects as shaders, vsynced swap.
// DEPENDS ON: render/renderer.h, render/gl_api.h, render/gl_atlas.h, render/gl_batch.h, render/gl_images.h,
//             render/gl_passes.h, render/gl_target.h, render/freetype_font.h
// EXPOSES: GlRenderer
#pragma once

#include <memory>
#include <cstdint>
#include <string>
#include <vector>

#include "render/freetype_font.h"
#include "render/gl_api.h"
#include "render/gl_atlas.h"
#include "render/gl_batch.h"
#include "render/gl_images.h"
#include "render/gl_passes.h"
#include "render/gl_target.h"
#include "render/renderer.h"

namespace witty {

class GlRenderer final : public Renderer {
public:
    // `window` is an SDL_Window created with SDL_WINDOW_OPENGL. Throws std::runtime_error when no OpenGL 3.3 context,
    // shader or font can be had; the caller then uses the SoftwareRenderer.
    GlRenderer(NativeWindowHandle window, int width_pixels, int height_pixels, float font_size_pixels,
               const std::string& font_family);
    ~GlRenderer() override;

    float cell_width() const override { return font_->cell_width(); }
    float cell_height() const override { return font_->cell_height(); }
    int columns_for_width(int width_pixels) const override;
    int rows_for_height(int height_pixels) const override;
    bool set_font_size(float font_size_pixels) override;
    void resize(int width_pixels, int height_pixels) override;
    bool draw(const SceneView& scene) override;
    bool paint(const SceneView& scene) override;
    bool read_pixel(int x, int y, std::uint32_t& bgra) override;
    bool paces_to_display() const override { return vsync_; }

private:
    // Owns the SDL context; declared first so it is deleted last, after every GL object below.
    struct Context {
        void* handle = nullptr;
        ~Context();
    };

    bool make_current();
    bool create_targets(int width, int height);
    // Makes `target` as large as the window when it is not yet. False when it cannot be had.
    bool ensure_target(GlTarget& target);
    // One try at the frame; false when the glyph atlas ran full.
    bool render_frame(const SceneView& scene);
    bool render_crawl(const SceneView& scene);
    void check_errors(const char* where);

    NativeWindowHandle window_;
    std::string font_family_;
    Context context_;
    GlApi gl_;
    std::unique_ptr<FreetypeFont> font_;
    GlyphAtlas atlas_;
    GlBatch batch_;
    GlImageCache images_;
    GlPasses passes_;
    GLuint quad_program_ = 0;
    GlTarget scene_;   // the flat picture of the panes and the tab bar
    GlTarget output_;  // after an effect
    GlTarget glow_a_;  // blur scratch and result of the retro look
    GlTarget glow_b_;
    GlTarget* final_ = nullptr;  // where the last drawn frame is
    int width_ = 1;
    int height_ = 1;
    bool vsync_ = false;
    int logged_errors_ = 0;
    std::vector<std::uint32_t> readback_;  // the last frame as 0xAARRGGBB, bottom row first; filled by read_pixel
};

}  // namespace witty
