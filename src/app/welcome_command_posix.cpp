// MODULE: app/welcome_command_posix
// RESPONSIBILITY: find_welcome_command for Linux: `/bin/sh -c "<witty> --welcome; exec <shell>"`, so the second witty process prints the welcome text through the pty and then the shell takes over.
// DEPENDS ON: app/welcome_command.h, paths/user_folders.h, text/text_encoding.h, log/log.h
// EXPOSES: find_welcome_command
#include "app/welcome_command.h"

#include <string>

#include "log/log.h"
#include "paths/user_folders.h"
#include "text/text_encoding.h"

namespace witty {

namespace {

// True when `path` is absolute and only has characters that /bin/sh reads as plain text. The pty command line
// splitter only knows double quotes, so the script has to be one quoted argument without quotes inside it.
bool is_plain_path(const std::string& path) {
    if (path.empty() || path[0] != '/') {
        return false;
    }
    for (char character : path) {
        bool plain = (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                     (character >= '0' && character <= '9') || std::string("/._-+@:,").find(character) != std::string::npos;
        if (!plain) {
            return false;
        }
    }
    return true;
}

}  // namespace

std::wstring find_welcome_command(const std::wstring& shell_command) {
    std::string witty_path = own_executable_path().string();
    std::string shell = utf8_from_utf16(shell_command);
    if (!is_plain_path(witty_path) || !is_plain_path(shell)) {
        log_error("welcome_command", "the welcome screen is off: a path of witty or the shell has characters other than letters, digits and /._-+@:,");
        return L"";
    }
    return utf16_from_utf8("/bin/sh -c \"" + witty_path + " --welcome; exec " + shell + "\"");
}

}  // namespace witty
