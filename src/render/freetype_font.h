// MODULE: render/freetype_font
// RESPONSIBILITY: A regular and a bold FreeType face at one pixel size, as a GlyphSource with a glyph cache.
// DEPENDS ON: render/glyph_source.h, FreeType
// EXPOSES: FreetypeFont
#pragma once

#include <ft2build.h>
#include FT_FREETYPE_H

#include <filesystem>
#include <map>
#include <string>
#include <utility>

#include "render/glyph_source.h"

namespace witty {

class FreetypeFont final : public GlyphSource {
public:
    FreetypeFont() = default;
    ~FreetypeFont() override;
    FreetypeFont(const FreetypeFont&) = delete;
    FreetypeFont& operator=(const FreetypeFont&) = delete;

    // `bold_file` may be empty or equal to `regular_file` (bold is then drawn with the regular face).
    // Returns false and fills `error` when the regular face cannot be loaded at `pixel_size` (1..500).
    bool load(const std::filesystem::path& regular_file, const std::filesystem::path& bold_file, float pixel_size,
              std::string& error);

    float cell_width() const override { return cell_width_; }
    float cell_height() const override { return cell_height_; }
    int baseline() const override { return baseline_; }
    const GlyphBitmap& glyph(char32_t codepoint, bool bold) override;

private:
    bool open_face(const std::filesystem::path& file, float pixel_size, FT_Face& face, std::string& error);

    FT_Library library_ = nullptr;
    FT_Face regular_ = nullptr;
    FT_Face bold_ = nullptr;
    float cell_width_ = 1.0f;
    float cell_height_ = 1.0f;
    int baseline_ = 1;
    std::map<std::pair<char32_t, bool>, GlyphBitmap> cache_;
    GlyphBitmap empty_;
};

}  // namespace witty
