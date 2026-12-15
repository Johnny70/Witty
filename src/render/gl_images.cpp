// MODULE: render/gl_images
// RESPONSIBILITY: Implementation of GlImageCache.
// DEPENDS ON: render/gl_images.h, render/image_pixels.h
// EXPOSES: see gl_images.h
#include "render/gl_images.h"

#include "render/image_pixels.h"

namespace witty {

namespace {

constexpr std::size_t kKeptImages = 32;
constexpr std::uint64_t kUnusedFrames = 2;  // never delete what the last frames drew

}  // namespace

GlImageCache::~GlImageCache() { clear(); }

void GlImageCache::clear() {
    for (Entry& entry : entries_) {
        if (entry.texture != 0) {
            gl_.glDeleteTextures(1, &entry.texture);
        }
    }
    entries_.clear();
}

void GlImageCache::begin_frame() {
    ++frame_;
    while (entries_.size() > kKeptImages && frame_ - entries_.back().last_used_frame > kUnusedFrames) {
        if (entries_.back().texture != 0) {
            gl_.glDeleteTextures(1, &entries_.back().texture);
        }
        entries_.pop_back();
    }
}

GLuint GlImageCache::texture_for(const std::shared_ptr<const Image>& image) {
    for (auto entry = entries_.begin(); entry != entries_.end(); ++entry) {
        if (entry->image == image) {
            entry->last_used_frame = frame_;
            entries_.splice(entries_.begin(), entries_, entry);
            return entries_.front().texture;
        }
    }
    Entry fresh = {image, 0, frame_};
    const std::vector<std::uint8_t>* pixels = decoded_image_pixels(image);
    if (pixels != nullptr) {
        gl_.glGenTextures(1, &fresh.texture);
        gl_.glBindTexture(GL_TEXTURE_2D, fresh.texture);
        gl_.glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        gl_.glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, image->width, image->height, 0, GL_BGRA, GL_UNSIGNED_BYTE, pixels->data());
        gl_.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        gl_.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        gl_.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl_.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    entries_.push_front(fresh);
    return fresh.texture;
}

}  // namespace witty
