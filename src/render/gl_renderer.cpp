// MODULE: render/gl_renderer
// RESPONSIBILITY: Implementation of GlRenderer.
// DEPENDS ON: render/gl_renderer.h, render/gl_scene_painter.h, render/gl_rain.h, render/crawl_scene.h, render/crawl_geometry.h,
//             render/gl_shader.h, render/gl_shaders.h, render/color_resolver.h, log/log.h
// EXPOSES: see gl_renderer.h
#include "render/gl_renderer.h"

#include <SDL.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "log/log.h"
#include "render/color_resolver.h"
#include "render/crawl_geometry.h"
#include "render/crawl_scene.h"
#include "render/gl_rain.h"
#include "render/gl_scene_painter.h"
#include "render/gl_shader.h"
#include "render/gl_shaders.h"

namespace witty {

namespace {

constexpr int kMaxLoggedErrors = 5;

SDL_Window* sdl_window_of(NativeWindowHandle window) { return static_cast<SDL_Window*>(window); }

}  // namespace

GlRenderer::Context::~Context() {
    if (handle != nullptr) {
        SDL_GL_DeleteContext(static_cast<SDL_GLContext>(handle));
    }
}

GlRenderer::GlRenderer(NativeWindowHandle window, int width_pixels, int height_pixels, float font_size_pixels,
                       const std::string& font_family)
    : window_(window),
      font_family_(font_family),
      atlas_(gl_),
      batch_(gl_, atlas_),
      images_(gl_),
      passes_(gl_),
      scene_(gl_),
      output_(gl_),
      glow_a_(gl_),
      glow_b_(gl_) {
    SDL_Window* sdl_window = sdl_window_of(window_);
    if (sdl_window == nullptr || (SDL_GetWindowFlags(sdl_window) & SDL_WINDOW_OPENGL) == 0) {
        throw std::runtime_error("the window has no OpenGL support");
    }
    context_.handle = SDL_GL_CreateContext(sdl_window);
    if (context_.handle == nullptr) {
        throw std::runtime_error(std::string("OpenGL context: ") + SDL_GetError());
    }
    if (!make_current()) {
        throw std::runtime_error(std::string("OpenGL context cannot be made current: ") + SDL_GetError());
    }
    std::string error;
    if (!load_gl_api(gl_, error)) {
        throw std::runtime_error(error);
    }
    const char* renderer_name = reinterpret_cast<const char*>(gl_.glGetString(GL_RENDERER));
    const char* version = reinterpret_cast<const char*>(gl_.glGetString(GL_VERSION));
    log_info("render", std::string("OpenGL ") + (version != nullptr ? version : "?") + " on " +
                           (renderer_name != nullptr ? renderer_name : "?"));
    font_ = load_font_family(font_family_, font_size_pixels, error);
    if (font_ == nullptr) {
        throw std::runtime_error("no usable font: " + error);
    }
    quad_program_ = build_gl_program(gl_, kQuadVertex, kQuadFragment, error);
    if (quad_program_ == 0) {
        throw std::runtime_error("shader: " + error);
    }
    if (!passes_.create(error)) {
        throw std::runtime_error("shader: " + error);
    }
    if (!atlas_.create() || !batch_.create(quad_program_)) {
        throw std::runtime_error("OpenGL buffers could not be created");
    }
    vsync_ = SDL_GL_SetSwapInterval(1) == 0;
    if (!vsync_) {
        log_info("render", std::string("no vsync: ") + SDL_GetError());
    }
    if (!create_targets(width_pixels, height_pixels)) {
        throw std::runtime_error("OpenGL framebuffer could not be created");
    }
}

GlRenderer::~GlRenderer() {
    make_current();
    if (quad_program_ != 0) {
        gl_.glDeleteProgram(quad_program_);
    }
    images_.clear();
}

bool GlRenderer::make_current() {
    return SDL_GL_MakeCurrent(sdl_window_of(window_), static_cast<SDL_GLContext>(context_.handle)) == 0;
}

bool GlRenderer::create_targets(int width, int height) {
    width_ = std::max(1, width);
    height_ = std::max(1, height);
    final_ = nullptr;
    readback_.clear();
    // The blur targets and the effect output are made when an effect first needs them.
    glow_a_.destroy();
    glow_b_.destroy();
    output_.destroy();
    return scene_.create(width_, height_);
}

bool GlRenderer::ensure_target(GlTarget& target) {
    return (target.width() == width_ && target.height() == height_) || target.create(width_, height_);
}

int GlRenderer::columns_for_width(int width_pixels) const {
    return std::max(1, static_cast<int>(std::floor(static_cast<float>(width_pixels) / font_->cell_width())));
}

int GlRenderer::rows_for_height(int height_pixels) const {
    return std::max(1, static_cast<int>(std::floor(static_cast<float>(height_pixels) / font_->cell_height())));
}

bool GlRenderer::set_font_size(float font_size_pixels) {
    std::string error;
    std::unique_ptr<FreetypeFont> font = load_font_family(font_family_, font_size_pixels, error);
    if (font == nullptr) {
        log_error("render", "font size not changed: " + error);
        return false;
    }
    font_ = std::move(font);
    if (make_current()) {
        atlas_.reset();
    }
    return true;
}

void GlRenderer::resize(int width_pixels, int height_pixels) {
    if (!make_current()) {
        return;
    }
    if (!create_targets(width_pixels, height_pixels)) {
        log_error("render", "the OpenGL framebuffer could not be resized");
    }
}

void GlRenderer::check_errors(const char* where) {
    GLenum code = gl_.glGetError();
    if (code != GL_NO_ERROR && logged_errors_ < kMaxLoggedErrors) {
        ++logged_errors_;
        log_error("render", std::string("OpenGL error ") + std::to_string(code) + " in " + where);
    }
}

bool GlRenderer::render_crawl(const SceneView& scene) {
    float width = static_cast<float>(width_);
    float height = static_cast<float>(height_);
    SceneView flat = crawl_flat_scene(scene, font_->cell_height(), height);
    scene_.bind();
    if (!emit_scene_gl(batch_, atlas_, images_, *font_, width, height, flat)) {
        return false;
    }
    batch_.draw(width_, height_);
    if (!ensure_target(output_)) {
        return true;
    }
    output_.bind();
    // Sky and stars, then the tilted picture, then the flat tab bar.
    batch_.clear();
    batch_.fill_rect(0.0f, 0.0f, width, height, color_from_rgb(scene.theme.background));
    for (const Star& star : crawl_stars(width, height)) {
        batch_.fill_rect(star.x, star.y, star.x + star.size, star.y + star.size,
                         make_color_f(0.85f * star.brightness, 0.90f * star.brightness, star.brightness, 1.0f));
    }
    batch_.draw(width_, height_);
    passes_.crawl(scene_, output_, scene);
    batch_.clear();
    if (!emit_tab_bar_gl(batch_, atlas_, *font_, scene)) {
        return false;
    }
    output_.bind();
    batch_.draw(width_, height_);
    final_ = &output_;
    return true;
}

bool GlRenderer::render_frame(const SceneView& scene) {
    ScreenEffect effect = scene.theme.effect;
    if (effect == ScreenEffect::Crawl) {
        if (!render_crawl(scene)) {
            return false;
        }
    } else {
        float width = static_cast<float>(width_);
        float height = static_cast<float>(height_);
        scene_.bind();
        if (!emit_scene_gl(batch_, atlas_, images_, *font_, width, height, scene)) {
            return false;
        }
        batch_.draw(width_, height_);
        final_ = &scene_;
        if (effect == ScreenEffect::Retro || effect == ScreenEffect::Crt) {
            bool ready = ensure_target(glow_a_) && ensure_target(glow_b_) && ensure_target(output_);
            if (ready) {
                passes_.retro(scene_, glow_a_, glow_b_, output_, scene);
                final_ = &output_;
            }
        }
    }
    if (scene.screensaver_running) {
        if (!emit_rain_gl(batch_, atlas_, *font_, width_, height_, scene.effect_time_ms)) {
            return false;
        }
        final_->bind();
        batch_.draw(width_, height_);
    }
    return true;
}

bool GlRenderer::draw(const SceneView& scene) {
    if (!make_current()) {
        log_error("render", std::string("OpenGL context lost: ") + SDL_GetError());
        return false;
    }
    images_.begin_frame();
    readback_.clear();
    gl_.glDisable(GL_SCISSOR_TEST);
    bool done = render_frame(scene);
    if (!done) {  // the atlas ran full: start it again (every glyph of this frame is uploaded again) and retry once
        atlas_.reset();
        done = render_frame(scene);
    }
    check_errors("draw");
    return done;
}

bool GlRenderer::paint(const SceneView& scene) {
    if (!draw(scene) || final_ == nullptr) {
        return false;
    }
    gl_.glBindFramebuffer(GL_READ_FRAMEBUFFER, final_->framebuffer());
    gl_.glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    gl_.glDisable(GL_SCISSOR_TEST);
    gl_.glBlitFramebuffer(0, 0, width_, height_, 0, 0, width_, height_, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    gl_.glBindFramebuffer(GL_FRAMEBUFFER, 0);
    check_errors("present");
    SDL_GL_SwapWindow(sdl_window_of(window_));
    return true;
}

bool GlRenderer::read_pixel(int x, int y, std::uint32_t& bgra) {
    if (final_ == nullptr || x < 0 || y < 0 || x >= width_ || y >= height_ || !make_current()) {
        return false;
    }
    if (readback_.empty()) {  // the first read after a frame fetches the whole picture, the next ones are free
        readback_.resize(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_));
        gl_.glBindFramebuffer(GL_READ_FRAMEBUFFER, final_->framebuffer());
        gl_.glPixelStorei(GL_PACK_ALIGNMENT, 4);
        gl_.glReadPixels(0, 0, width_, height_, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, readback_.data());
        gl_.glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    bgra = readback_[static_cast<std::size_t>(height_ - 1 - y) * static_cast<std::size_t>(width_) + static_cast<std::size_t>(x)];
    return true;
}

}  // namespace witty
