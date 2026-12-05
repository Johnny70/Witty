// MODULE: app/graphics_file_reader
// RESPONSIBILITY: Read the files a program names in graphics commands (t=f, t=t), within the path whitelist.
// DEPENDS ON: app/graphics_path_policy.h, vt/graphics/file_reader.h, log/log.h, Win32
// EXPOSES: read_graphics_file
#pragma once

#include <string>

namespace witty {

// Allowed: regular files inside the temp directory or the user profile, at most 64 MiB; with
// `delete_after` (t=t) only inside the temp directory and named *tty-graphics-protocol*, and the file
// is deleted after reading. The real path (after links) is checked too. Refusals are logged.
// Matches vt/graphics/file_reader.h (GraphicsFileReader).
bool read_graphics_file(const std::string& path, bool delete_after, std::string& bytes, std::string& error);

}  // namespace witty
