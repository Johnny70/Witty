// MODULE: render/freetype_font
// RESPONSIBILITY: A regular and a bold FreeType face at one pixel size, as a GlyphSource with a glyph cache and fallback fonts (found through fontconfig) for characters the main font lacks.
// DEPENDS ON: render/glyph_source.h, FreeType
// EXPOSES: FreetypeFont
#pragma once

#include <ft2build.h>
#include FT_FREETYPE_H

#include <filesystem>
#include <map>
#include <memory>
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
    // The face to draw `codepoint` with: `preferred` when it has the glyph, else a fallback font file that has it, else null.
    FT_Face face_for(FT_Face preferred, char32_t codepoint);
    bool open_face(const std::filesystem::path& file, float pixel_size, FT_Face& face, std::string& error);

    FT_Library library_ = nullptr;
    FT_Face regular_ = nullptr;
    FT_Face bold_ = nullptr;
    float cell_width_ = 1.0f;
    float cell_height_ = 1.0f;
    int baseline_ = 1;
    float pixel_size_ = 0.0f;
    std::map<std::filesystem::path, FT_Face> fallback_faces_;       // opened lazily, sized like the main font
    std::map<char32_t, FT_Face> fallback_for_;                      // null: no font has this character
    std::map<std::pair<char32_t, bool>, GlyphBitmap> cache_;
    GlyphBitmap empty_;
};

// The regular and bold face of `family` (UTF-8, empty = the system's monospace font) at `pixel_size`, found through
// fontconfig. Null with the reason in `error` when no font can be had.
std::unique_ptr<FreetypeFont> load_font_family(const std::string& family, float pixel_size, std::string& error);

}  // namespace witty
