// MODULE: app/welcome_command_posix
// RESPONSIBILITY: find_welcome_command for Linux: the welcome screen is not available yet, so no command is built.
// DEPENDS ON: app/welcome_command.h
// EXPOSES: find_welcome_command
#include "app/welcome_command.h"

namespace witty {

std::wstring find_welcome_command(const std::wstring&) { return L""; }

}  // namespace witty
