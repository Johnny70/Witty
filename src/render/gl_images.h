// MODULE: render/gl_images
// RESPONSIBILITY: Keeps the images of the graphics protocol as GPU textures, uploaded once and dropped when long unused.
// DEPENDS ON: render/gl_api.h, render/image_pixels.h
// EXPOSES: GlImageCache
#pragma once

#include <list>
#include <memory>

#include "render/gl_api.h"
#include "vt/graphics/visible_placements.h"

namespace witty {

class GlImageCache {
public:
    explicit GlImageCache(const GlApi& gl) : gl_(gl) {}
    ~GlImageCache();
    GlImageCache(const GlImageCache&) = delete;
    GlImageCache& operator=(const GlImageCache&) = delete;

    // Call once per frame before the scene is built: textures of images not used for a while are deleted here, never
    // while a frame is being built.
    void begin_frame();
    // The texture of `image`, 0 when it cannot be shown.
    GLuint texture_for(const std::shared_ptr<const Image>& image);
    void clear();

private:
    struct Entry {
        std::shared_ptr<const Image> image;  // keeps the key from being reused
        GLuint texture;                      // 0 = cannot be shown
        std::uint64_t last_used_frame;
    };
    const GlApi& gl_;
    std::list<Entry> entries_;
    std::uint64_t frame_ = 0;
};

}  // namespace witty
