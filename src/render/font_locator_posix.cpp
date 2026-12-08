// MODULE: render/font_locator_posix
// RESPONSIBILITY: Implementation of find_font_file.
// DEPENDS ON: render/font_locator_posix.h, log/log.h, fontconfig
// EXPOSES: see font_locator_posix.h
#include "render/font_locator_posix.h"

#include <fontconfig/fontconfig.h>

#include "log/log.h"

namespace witty {

namespace {

constexpr const char* kDefaultFamily = "monospace";

}  // namespace

std::filesystem::path find_font_file(const std::string& family, bool bold) {
    std::string wanted = family.empty() ? kDefaultFamily : family;
    FcPattern* pattern = FcPatternCreate();
    if (pattern == nullptr) {
        log_error("font", "fontconfig could not create a pattern");
        return std::filesystem::path();
    }
    FcPatternAddString(pattern, FC_FAMILY, reinterpret_cast<const FcChar8*>(wanted.c_str()));
    FcPatternAddInteger(pattern, FC_WEIGHT, bold ? FC_WEIGHT_BOLD : FC_WEIGHT_REGULAR);
    FcConfigSubstitute(nullptr, pattern, FcMatchPattern);
    FcDefaultSubstitute(pattern);
    FcResult result = FcResultNoMatch;
    FcPattern* match = FcFontMatch(nullptr, pattern, &result);
    std::filesystem::path file;
    FcChar8* file_name = nullptr;
    if (match != nullptr && FcPatternGetString(match, FC_FILE, 0, &file_name) == FcResultMatch) {
        file = reinterpret_cast<const char*>(file_name);
    } else {
        log_error("font", "fontconfig has no font for " + wanted);
    }
    if (match != nullptr) {
        FcPatternDestroy(match);
    }
    FcPatternDestroy(pattern);
    return file;
}

std::filesystem::path find_font_file_for_codepoint(char32_t codepoint) {
    FcCharSet* characters = FcCharSetCreate();
    FcPattern* pattern = FcPatternCreate();
    std::filesystem::path file;
    if (characters != nullptr && pattern != nullptr && FcCharSetAddChar(characters, static_cast<FcChar32>(codepoint))) {
        FcPatternAddString(pattern, FC_FAMILY, reinterpret_cast<const FcChar8*>(kDefaultFamily));
        FcPatternAddCharSet(pattern, FC_CHARSET, characters);
        FcConfigSubstitute(nullptr, pattern, FcMatchPattern);
        FcDefaultSubstitute(pattern);
        FcResult result = FcResultNoMatch;
        FcPattern* match = FcFontMatch(nullptr, pattern, &result);
        FcCharSet* covered = nullptr;
        FcChar8* file_name = nullptr;
        if (match != nullptr && FcPatternGetCharSet(match, FC_CHARSET, 0, &covered) == FcResultMatch &&
            FcCharSetHasChar(covered, static_cast<FcChar32>(codepoint)) &&
            FcPatternGetString(match, FC_FILE, 0, &file_name) == FcResultMatch) {
            file = reinterpret_cast<const char*>(file_name);
        }
        if (match != nullptr) {
            FcPatternDestroy(match);
        }
    }
    if (pattern != nullptr) {
        FcPatternDestroy(pattern);
    }
    if (characters != nullptr) {
        FcCharSetDestroy(characters);
    }
    return file;
}

}  // namespace witty
