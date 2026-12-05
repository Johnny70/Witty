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

}  // namespace witty
