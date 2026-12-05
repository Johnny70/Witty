// MODULE: pty/shell_locator
// RESPONSIBILITY: Find the shell to start, using only fixed, whitelisted install paths.
// DEPENDS ON: Win32 environment and file attribute APIs, log/log.h
// EXPOSES: first_existing_file, find_default_shell_command
#pragma once

#include <string>
#include <vector>

namespace witty {

// Returns the first path in `candidates` that is an existing file, or an empty string.
std::wstring first_existing_file(const std::vector<std::wstring>& candidates);

// PowerShell 7 under %ProgramFiles%, else Windows PowerShell under %SystemRoot%.
// Returns the quoted command line (path, -NoLogo and a prompt wrapper that reports the current folder with OSC 7),
// or empty (and logs) if none exists.
// The PATH and the current directory are never searched.
std::wstring find_default_shell_command();

}  // namespace witty
