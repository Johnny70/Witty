// MODULE: render/font_locator_posix
// RESPONSIBILITY: Find the font file of a family (default monospace) through fontconfig.
// DEPENDS ON: fontconfig
// EXPOSES: find_font_file
#pragma once

#include <filesystem>
#include <string>

namespace witty {

// `family` is UTF-8; empty means "monospace". Returns the file of the best match, or an empty path
// (logged) when fontconfig has none.
std::filesystem::path find_font_file(const std::string& family, bool bold);

}  // namespace witty
