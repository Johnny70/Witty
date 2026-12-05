// MODULE: session/osc7_path
// RESPONSIBILITY: Turn the path of an OSC 7 file:// URI into a Windows folder path.
// DEPENDS ON: standard library
// EXPOSES: folder_from_osc7_path
#pragma once

#include <string>

namespace witty {

// "/C:/Users/me" -> "C:/Users/me" (shells report the drive after a leading slash). Returns "" for
// anything that is not a drive path (a Unix path, a UNC path, an empty string).
std::string folder_from_osc7_path(const std::string& path);

}  // namespace witty
