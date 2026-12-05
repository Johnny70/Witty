// MODULE: pty/shell_locator_posix
// RESPONSIBILITY: Find the shell on Linux: $SHELL when it is an absolute path to an executable file, else /bin/sh.
// DEPENDS ON: pty/shell_locator.h, text/text_encoding.h, log/log.h, POSIX
// EXPOSES: see shell_locator.h
#include "pty/shell_locator.h"

#include <unistd.h>

#include <cstdlib>
#include <filesystem>
#include <system_error>

#include "log/log.h"
#include "text/text_encoding.h"

namespace witty {

namespace {

bool is_executable_file(const std::filesystem::path& path) {
    std::error_code error;
    return std::filesystem::is_regular_file(path, error) && access(path.c_str(), X_OK) == 0;
}

}  // namespace

std::wstring first_existing_file(const std::vector<std::wstring>& candidates) {
    for (const std::wstring& candidate : candidates) {
        std::error_code error;
        if (!candidate.empty() && std::filesystem::is_regular_file(utf8_from_utf16(candidate), error)) {
            return candidate;
        }
    }
    return L"";
}

std::wstring find_default_shell_command() {
    std::vector<std::filesystem::path> candidates;
    const char* from_environment = std::getenv("SHELL");
    if (from_environment != nullptr && from_environment[0] == '/') {
        candidates.push_back(from_environment);
    }
    candidates.push_back("/bin/sh");
    for (const std::filesystem::path& candidate : candidates) {
        if (is_executable_file(candidate)) {
            return utf16_from_utf8(candidate.string());
        }
    }
    log_error("shell_locator", "no usable shell: $SHELL and /bin/sh are missing");
    return L"";
}

}  // namespace witty
