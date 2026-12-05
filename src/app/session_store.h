// MODULE: app/session_store
// RESPONSIBILITY: Read and write the session file on disk.
// DEPENDS ON: session/session_file.h, paths/app_data_folder.h, log/log.h
// EXPOSES: default_session_path, save_session_file, load_session_file
#pragma once

#include <filesystem>
#include <string>

#include "session/session_file.h"

namespace witty {

// "%APPDATA%\Witty\session.txt", the only place a session is read from or written to. Empty when
// %APPDATA% is not set.
std::filesystem::path default_session_path();

// Writes `session` to `path` through a temporary file, so an interrupted write never leaves half a
// session behind. Creates the folder when it is missing. Failures are logged and returned in `error`.
bool save_session_file(const std::filesystem::path& path, const SavedSession& session, std::string& error);

// False with `error` filled when the file is missing, unreadable, larger than kMaxSessionFileBytes
// or not a valid session. A missing file is only logged as info.
bool load_session_file(const std::filesystem::path& path, SavedSession& session, std::string& error);

}  // namespace witty
