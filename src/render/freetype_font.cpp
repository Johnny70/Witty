// MODULE: render/freetype_font
// RESPONSIBILITY: Implementation of FreetypeFont.
// DEPENDS ON: render/freetype_font.h, log/log.h
// EXPOSES: see freetype_font.h
#include "render/freetype_font.h"

#include <cmath>

#include "log/log.h"
#include "render/font_locator_posix.h"

namespace witty {

namespace {

constexpr float kMinPixelSize = 1.0f;
constexpr float kMaxPixelSize = 500.0f;
constexpr FT_Pos kSubpixelsPerPixel = 64;  // FreeType metrics are in 1/64 pixel

int whole_pixels_up(FT_Pos metric) { return static_cast<int>((metric + kSubpixelsPerPixel - 1) / kSubpixelsPerPixel); }

}  // namespace

FreetypeFont::~FreetypeFont() {
    for (auto& fallback : fallback_faces_) {
        FT_Done_Face(fallback.second);
    }
    if (bold_ != nullptr && bold_ != regular_) {
        FT_Done_Face(bold_);
    }
    if (regular_ != nullptr) {
        FT_Done_Face(regular_);
    }
    if (library_ != nullptr) {
        FT_Done_FreeType(library_);
    }
}

bool FreetypeFont::open_face(const std::filesystem::path& file, float pixel_size, FT_Face& face, std::string& error) {
    if (FT_New_Face(library_, file.c_str(), 0, &face) != 0) {
        error = "cannot open font file " + file.string();
        face = nullptr;
        return false;
    }
    if (FT_Set_Pixel_Sizes(face, 0, static_cast<FT_UInt>(std::lround(pixel_size))) != 0) {
        error = "font " + file.string() + " cannot be sized to " + std::to_string(pixel_size) + " pixels";
        FT_Done_Face(face);
        face = nullptr;
        return false;
    }
    return true;
}

bool FreetypeFont::load(const std::filesystem::path& regular_file, const std::filesystem::path& bold_file,
                        float pixel_size, std::string& error) {
    if (!(pixel_size >= kMinPixelSize && pixel_size <= kMaxPixelSize)) {
        error = "font size must be between 1 and 500 pixels";
        return false;
    }
    if (library_ == nullptr && FT_Init_FreeType(&library_) != 0) {
        error = "FreeType could not start";
        library_ = nullptr;
        return false;
    }
    pixel_size_ = pixel_size;
    if (!open_face(regular_file, pixel_size, regular_, error)) {
        log_error("font", error);
        return false;
    }
    if (bold_file.empty() || bold_file == regular_file || !open_face(bold_file, pixel_size, bold_, error)) {
        bold_ = regular_;
    }
    cell_height_ = static_cast<float>(whole_pixels_up(regular_->size->metrics.ascender) +
                                      whole_pixels_up(-regular_->size->metrics.descender));
    baseline_ = whole_pixels_up(regular_->size->metrics.ascender);
    if (FT_Load_Char(regular_, 'M', FT_LOAD_DEFAULT) != 0) {
        error = "font has no letter M to measure the cell width";
        log_error("font", error);
        return false;
    }
    cell_width_ = static_cast<float>(std::lround(static_cast<double>(regular_->glyph->advance.x) / kSubpixelsPerPixel));
    cache_.clear();
    return cell_width_ >= 1.0f;
}

FT_Face FreetypeFont::face_for(FT_Face preferred, char32_t codepoint) {
    if (preferred != nullptr && FT_Get_Char_Index(preferred, codepoint) != 0) {
        return preferred;
    }
    auto known = fallback_for_.find(codepoint);
    if (known != fallback_for_.end()) {
        return known->second;
    }
    FT_Face face = nullptr;
    std::filesystem::path file = find_font_file_for_codepoint(codepoint);
    if (!file.empty()) {
        auto opened = fallback_faces_.find(file);
        if (opened == fallback_faces_.end()) {
            std::string error;
            FT_Face fresh = nullptr;
            if (open_face(file, pixel_size_, fresh, error)) {
                opened = fallback_faces_.emplace(file, fresh).first;
            }
        }
        face = opened == fallback_faces_.end() ? nullptr : opened->second;
    }
    fallback_for_[codepoint] = face;  // also a miss: fontconfig is not asked again for this character
    return face;
}

const GlyphBitmap& FreetypeFont::glyph(char32_t codepoint, bool bold) {
    std::pair<char32_t, bool> key(codepoint, bold);
    std::map<std::pair<char32_t, bool>, GlyphBitmap>::iterator found = cache_.find(key);
    if (found != cache_.end()) {
        return found->second;
    }
    GlyphBitmap bitmap;
    FT_Face face = face_for(bold ? bold_ : regular_, codepoint);
    if (face != nullptr && FT_Get_Char_Index(face, codepoint) != 0 && FT_Load_Char(face, codepoint, FT_LOAD_RENDER) == 0 &&
        face->glyph->bitmap.pixel_mode == FT_PIXEL_MODE_GRAY) {
        const FT_Bitmap& source = face->glyph->bitmap;
        bitmap.width = static_cast<int>(source.width);
        bitmap.height = static_cast<int>(source.rows);
        bitmap.left = face->glyph->bitmap_left;
        bitmap.top = face->glyph->bitmap_top;
        bitmap.coverage.resize(static_cast<std::size_t>(bitmap.width) * static_cast<std::size_t>(bitmap.height));
        for (int row = 0; row < bitmap.height; ++row) {
            const unsigned char* line = source.buffer + static_cast<std::ptrdiff_t>(row) * source.pitch;
            for (int column = 0; column < bitmap.width; ++column) {
                bitmap.coverage[static_cast<std::size_t>(row) * static_cast<std::size_t>(bitmap.width) +
                                static_cast<std::size_t>(column)] = line[column];
            }
        }
    }
    return cache_.emplace(key, std::move(bitmap)).first->second;
}

std::unique_ptr<FreetypeFont> load_font_family(const std::string& family, float pixel_size, std::string& error) {
    std::filesystem::path regular = find_font_file(family, false);
    if (regular.empty()) {
        error = "fontconfig found no font for '" + family + "'";
        return nullptr;
    }
    std::unique_ptr<FreetypeFont> font = std::make_unique<FreetypeFont>();
    if (!font->load(regular, find_font_file(family, true), pixel_size, error)) {
        return nullptr;
    }
    return font;
}

}  // namespace witty
