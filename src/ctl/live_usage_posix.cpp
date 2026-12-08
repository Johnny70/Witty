// MODULE: ctl/live_usage_posix
// RESPONSIBILITY: run_live_usage and launch_live_usage for Linux: a small background process that reads the screen of the pane over the remote control socket, finds the CPU/RAM/GPU bars and rewrites them about every 250 ms.
// DEPENDS ON: ctl/live_usage.h, remote/remote_client.h, welcome/welcome_usage.h, welcome/system_stats.h, paths/user_folders.h, log/log.h
// EXPOSES: see live_usage.h
#include "ctl/live_usage.h"

#include <fcntl.h>
#include <spawn.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

#include "log/log.h"
#include "paths/user_folders.h"
#include "remote/remote_client.h"
#include "welcome/system_stats.h"
#include "welcome/welcome_text.h"
#include "welcome/welcome_usage.h"

extern char** environ;

namespace witty {

namespace {

// The text of the "text" member of a get-text reply (JSON string escapes undone); "" when it has none.
std::string text_of_reply(const std::string& reply) {
    size_t start = reply.find("\"text\":\"");
    if (start == std::string::npos) {
        return "";
    }
    std::string text;
    for (size_t position = start + 8; position < reply.size(); ++position) {
        char character = reply[position];
        if (character == '"') {
            break;
        }
        if (character != '\\' || position + 1 >= reply.size()) {
            text.push_back(character);
            continue;
        }
        char escaped = reply[++position];
        if (escaped == 'n') {
            text.push_back('\n');
        } else if (escaped == 'u' && position + 4 < reply.size()) {
            // Only \u00XX is produced for control characters; a longer code is not needed for the labels.
            text.push_back(static_cast<char>(std::strtol(reply.substr(position + 1, 4).c_str(), nullptr, 16)));
            position += 4;
        } else if (escaped != 'r') {
            text.push_back(escaped);
        }
    }
    return text;
}

std::vector<int> pane_ids_of(const std::string& list_reply) {
    std::vector<int> ids;
    for (size_t position = list_reply.find("{\"id\":"); position != std::string::npos;
         position = list_reply.find("{\"id\":", position + 1)) {
        ids.push_back(std::atoi(list_reply.c_str() + position + 6));
    }
    return ids;
}

// True when the screen column `column` (counted in characters, not bytes: the rows hold multi-byte characters) of
// `line` starts with `label`.
bool starts_with_at(const std::string& line, size_t column, const char* label) {
    size_t byte = 0;
    for (size_t shown = 0; shown < column && byte < line.size(); ++shown) {
        ++byte;
        while (byte < line.size() && (static_cast<unsigned char>(line[byte]) & 0xC0) == 0x80) {
            ++byte;
        }
    }
    return line.size() >= byte + 3 && line.compare(byte, 3, label) == 0;
}

// The 0-based screen row of the CPU bar when some pane shows CPU, RAM and GPU rows one below the other at `column`.
std::optional<int> find_usage_row(unsigned long terminal, int column, std::string& error) {
    std::string reply;
    if (!send_remote_request(terminal, "list", reply, error)) {
        return std::nullopt;
    }
    for (int pane : pane_ids_of(reply)) {
        if (!send_remote_request(terminal, "get-text pane=" + std::to_string(pane) + " extent=screen", reply, error)) {
            return std::nullopt;
        }
        std::vector<std::string> lines;
        std::string text = text_of_reply(reply);
        for (size_t start = 0; start <= text.size();) {
            size_t end = text.find('\n', start);
            end = end == std::string::npos ? text.size() : end;
            lines.push_back(text.substr(start, end - start));
            start = end + 1;
        }
        for (size_t row = 0; row + 2 < lines.size(); ++row) {
            if (starts_with_at(lines[row], static_cast<size_t>(column), "CPU") &&
                starts_with_at(lines[row + 1], static_cast<size_t>(column), "RAM") &&
                starts_with_at(lines[row + 2], static_cast<size_t>(column), "GPU")) {
                return static_cast<int>(row);
            }
        }
    }
    return std::nullopt;
}

}  // namespace

int run_live_usage(unsigned long console_owner) {
    WelcomeFacts facts;
    winsize size = {};
    facts.columns = ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0 ? size.ws_col : 80;
    int usage_column = build_welcome_screen(facts).usage_column;
    while (true) {
        read_system_facts(facts);  // takes about 250 ms, which is also the pause between redraws
        // The row is looked up only now: the screen may have scrolled during the measurement above.
        std::string error;
        std::optional<int> row = find_usage_row(console_owner, usage_column, error);
        if (!row.has_value()) {
            if (!error.empty()) {
                log_error("live_usage", "ended: " + error);  // the window closed, or the socket is gone
            }
            return 0;  // no error: the bars scrolled away, were cleared or the shell ended
        }
        std::string text = usage_overwrite_text(*row, usage_column, facts);
        if (write(STDOUT_FILENO, text.data(), text.size()) != static_cast<ssize_t>(text.size())) {
            return 1;
        }
    }
}

bool launch_live_usage() {
    const char* owner = std::getenv("WITTY_PID");
    std::string path = own_executable_path().string();
    if (owner == nullptr || owner[0] == '\0' || path.empty()) {
        log_error("live_usage", "not inside a Witty pane (no WITTY_PID) or own path unavailable");
        return false;
    }
    std::string program = path;
    std::string flag = "--welcome-live";
    std::string pid = owner;
    char* arguments[] = {program.data(), flag.data(), pid.data(), nullptr};
    // Own session, so the shell's job control does not touch it; stdout stays the pane's pty, stdin and stderr go away.
    posix_spawnattr_t attributes;
    posix_spawnattr_init(&attributes);
    posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSID);
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
    pid_t child = 0;
    int result = posix_spawn(&child, path.c_str(), &actions, &attributes, arguments, environ);
    posix_spawn_file_actions_destroy(&actions);
    posix_spawnattr_destroy(&attributes);
    if (result != 0) {
        log_error("live_usage", "posix_spawn failed, error " + std::to_string(result));
        return false;
    }
    return true;
}

}  // namespace witty
