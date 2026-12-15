// MODULE: render/gl_atlas
// RESPONSIBILITY: Implementation of GlyphAtlas.
// DEPENDS ON: render/gl_atlas.h
// EXPOSES: see gl_atlas.h
#include "render/gl_atlas.h"

#include <vector>

namespace witty {

namespace {

constexpr int kPadding = 1;     // empty texels around every glyph, so linear filtering never reaches the next one
constexpr int kWhiteBlock = 4;  // the top left corner is solid white; shelves start below it

}  // namespace

GlyphAtlas::~GlyphAtlas() {
    if (texture_ != 0) {
        gl_.glDeleteTextures(1, &texture_);
    }
}

bool GlyphAtlas::create() {
    gl_.glGenTextures(1, &texture_);
    gl_.glBindTexture(GL_TEXTURE_2D, texture_);
    gl_.glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl_.glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, kSize, kSize, 0, GL_RED, GL_UNSIGNED_BYTE, nullptr);
    gl_.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl_.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl_.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl_.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    clear_texture();
    return gl_.glGetError() == GL_NO_ERROR;
}

void GlyphAtlas::clear_texture() {
    std::vector<std::uint8_t> white(static_cast<std::size_t>(kWhiteBlock * kWhiteBlock), 255);
    gl_.glBindTexture(GL_TEXTURE_2D, texture_);
    gl_.glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl_.glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kWhiteBlock, kWhiteBlock, GL_RED, GL_UNSIGNED_BYTE, white.data());
    shelf_x_ = 0;
    shelf_y_ = kWhiteBlock;
    shelf_height_ = 0;
}

void GlyphAtlas::reset() {
    glyphs_.clear();
    full_ = false;
    clear_texture();
}

const AtlasGlyph* GlyphAtlas::glyph(GlyphSource& font, char32_t codepoint, bool bold) {
    std::pair<char32_t, bool> key(codepoint, bold);
    auto found = glyphs_.find(key);
    if (found != glyphs_.end()) {
        return &found->second;
    }
    const GlyphBitmap& bitmap = font.glyph(codepoint, bold);
    AtlasGlyph result;
    if (bitmap.width > 0 && bitmap.height > 0) {
        int needed_width = bitmap.width + kPadding;
        int needed_height = bitmap.height + kPadding;
        if (shelf_x_ + needed_width > kSize) {  // next shelf
            shelf_y_ += shelf_height_;
            shelf_x_ = 0;
            shelf_height_ = 0;
        }
        if (needed_width > kSize || shelf_y_ + needed_height > kSize) {
            full_ = true;
            return nullptr;
        }
        gl_.glBindTexture(GL_TEXTURE_2D, texture_);
        gl_.glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        gl_.glTexSubImage2D(GL_TEXTURE_2D, 0, shelf_x_, shelf_y_, bitmap.width, bitmap.height, GL_RED, GL_UNSIGNED_BYTE,
                            bitmap.coverage.data());
        result.empty = false;
        result.width = bitmap.width;
        result.height = bitmap.height;
        result.left = bitmap.left;
        result.top = bitmap.top;
        float size = static_cast<float>(kSize);
        result.u0 = static_cast<float>(shelf_x_) / size;
        result.v0 = static_cast<float>(shelf_y_) / size;
        result.u1 = static_cast<float>(shelf_x_ + bitmap.width) / size;
        result.v1 = static_cast<float>(shelf_y_ + bitmap.height) / size;
        shelf_x_ += needed_width;
        shelf_height_ = needed_height > shelf_height_ ? needed_height : shelf_height_;
    }
    return &glyphs_.emplace(key, result).first->second;
}

}  // namespace witty
