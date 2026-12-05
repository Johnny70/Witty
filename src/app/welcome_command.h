// MODULE: app/welcome_command
// RESPONSIBILITY: Build the command line that shows the welcome screen (witty.exe --welcome) and then starts the shell.
// DEPENDS ON: pty/shell_locator.h, log/log.h, Win32
// EXPOSES: build_welcome_command, find_welcome_command
#pragma once

#include <string>

namespace witty {

// `cmd.exe /d /s /c "start "" /wait "<witty.exe>" --welcome & <shell_command>"`. The welcome text is printed by
// a second witty.exe process through the pty, so the terminal and the shell agree on where the cursor is when the prompt appears.
// Returns false with `error` filled when a path contains a character cmd.exe would treat as syntax
// (" & ^ % ! | < >) or a path is not an absolute drive path.
bool build_welcome_command(const std::wstring& cmd_path, const std::wstring& witty_path,
                           const std::wstring& shell_command, std::wstring& command, std::string& error);

// Uses %SystemRoot%\System32\cmd.exe and the running witty.exe itself.
// Returns "" (and logs why) when cmd.exe is missing or the paths are refused.
std::wstring find_welcome_command(const std::wstring& shell_command);

}  // namespace witty
