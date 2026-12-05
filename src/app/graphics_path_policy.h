// MODULE: app/graphics_path_policy
// RESPONSIBILITY: Decide which file paths a program may name in a graphics command (t=f, t=t).
// DEPENDS ON: standard library
// EXPOSES: drive_path_is_plain, graphics_path_allowed, graphics_temp_file_name_ok
#pragma once

#include <string>
#include <vector>

namespace witty {

// True when `path` is an absolute drive path (C:\... or C:/...) with no ".." part and no stream,
// device or wildcard syntax (':' after the drive, '?', '*', '<', '>', '|', '"'). Not UNC. Pure text check.
bool drive_path_is_plain(const std::wstring& path);

// True when `path` is an absolute drive path (C:\... or C:/...), has no ".." part, no stream or
// device syntax (':' after the drive, '?' , '*'), is not a UNC path, and lies inside one of `roots`
// (compared case-insensitively, whole path parts only). Pure text check, no file access.
bool graphics_path_allowed(const std::wstring& path, const std::vector<std::wstring>& roots);

// t=t files must be named like the protocol says: the file name contains "tty-graphics-protocol".
bool graphics_temp_file_name_ok(const std::wstring& path);

}  // namespace witty
