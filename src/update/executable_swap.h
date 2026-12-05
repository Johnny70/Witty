// MODULE: update/executable_swap
// RESPONSIBILITY: Replace the running witty.exe with a downloaded one (rename trick) and clean up afterwards.
// DEPENDS ON: Win32, log/log.h
// EXPOSES: install_executable, remove_previous_executable
#pragma once

#include <string>

namespace witty {

// Writes `bytes` next to `exe_path` as "<exe>.new", renames the running exe to "<exe>.old" and the new file
// to `exe_path`. The bytes must start with "MZ". On failure the old exe is back in place, returns false,
// puts the reason in `error` and logs it.
bool install_executable(const std::wstring& exe_path, const std::string& bytes, std::string& error);

// Deletes "<exe>.old" left by an earlier update. A missing file is fine; other failures are logged.
void remove_previous_executable(const std::wstring& exe_path);

}  // namespace witty
