// MODULE: app/start_directory
// RESPONSIBILITY: Check a folder that a new shell should start in (from a session file or a remote request).
// DEPENDS ON: app/graphics_path_policy.h, text/text_encoding.h, log/log.h, Win32
// EXPOSES: checked_start_directory
#pragma once

#include <string>

namespace witty {

// Returns the folder as a Windows path (backslashes) when `path_utf8` is a plain absolute drive path
// (see drive_path_is_plain) of a folder that exists. Returns "" for an empty input (start in the default
// folder) and, with a log entry, for a path that is refused or missing.
std::wstring checked_start_directory(const std::string& path_utf8);

}  // namespace witty
