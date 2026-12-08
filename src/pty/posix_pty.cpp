// MODULE: pty/posix_pty
// RESPONSIBILITY: Implementation of PosixPty: forkpty, poll-based reader, TIOCSWINSZ, child cleanup.
// DEPENDS ON: pty/posix_pty.h, pty/command_line_split.h, log/log.h
// EXPOSES: see posix_pty.h
#include "pty/posix_pty.h"

#include <poll.h>
#include <pty.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include "log/log.h"
#include "pty/command_line_split.h"

extern char** environ;

namespace witty {

namespace {

constexpr int kMaxDimension = 10000;

std::vector<std::string> environment_with_terminal_name() {
    std::vector<std::string> variables;
    for (char** entry = environ; entry != nullptr && *entry != nullptr; ++entry) {
        if (std::strncmp(*entry, "TERM=", 5) != 0 && std::strncmp(*entry, "WITTY_PID=", 10) != 0) {
            variables.push_back(*entry);
        }
    }
    variables.push_back("TERM=xterm-256color");
    // The process id of this terminal: programs in the pane use it to reach the remote control socket (welcome screen bars).
    variables.push_back("WITTY_PID=" + std::to_string(getpid()));
    return variables;
}

std::vector<char*> pointers_of(std::vector<std::string>& strings) {
    std::vector<char*> pointers;
    for (std::string& text : strings) {
        pointers.push_back(text.data());
    }
    pointers.push_back(nullptr);
    return pointers;
}

bool size_is_valid(int columns, int rows) {
    return columns > 0 && columns <= kMaxDimension && rows > 0 && rows <= kMaxDimension;
}

}  // namespace

PosixPty::~PosixPty() { close(); }

bool PosixPty::fail(const std::string& step) {
    last_error_ = step + ": " + std::strerror(errno);
    log_error("pty", last_error_);
    close();
    return false;
}

bool PosixPty::start(const PtyConfig& config) {
    last_error_.clear();
    if (master_fd_ != -1) {
        last_error_ = "pty already started";
        log_error("pty", last_error_);
        return false;
    }
    std::vector<std::string> arguments = split_command_line(config.command_line);
    if (!size_is_valid(config.columns, config.rows) || arguments.empty() || arguments[0].empty() ||
        arguments[0][0] != '/') {
        last_error_ = "invalid pty config (size, or the program is not an absolute path)";
        log_error("pty", last_error_);
        return false;
    }
    int wake[2] = {-1, -1};
    if (pipe(wake) != 0) {
        return fail("pipe");
    }
    wake_read_fd_ = wake[0];
    wake_write_fd_ = wake[1];

    // Everything the child needs is prepared before fork: only async-signal-safe calls run after it.
    std::vector<std::string> environment = environment_with_terminal_name();
    std::vector<char*> argv = pointers_of(arguments);
    std::vector<char*> envp = pointers_of(environment);
    const char* directory = config.working_directory.empty() ? nullptr : config.working_directory.c_str();

    struct winsize size = {};
    size.ws_col = static_cast<unsigned short>(config.columns);
    size.ws_row = static_cast<unsigned short>(config.rows);
    child_ = forkpty(&master_fd_, nullptr, nullptr, &size);
    if (child_ < 0) {
        return fail("forkpty");
    }
    if (child_ == 0) {
        if (directory != nullptr && chdir(directory) != 0) {
            _exit(126);
        }
        execve(argv[0], argv.data(), envp.data());
        _exit(127);
    }
    return true;
}

bool PosixPty::write(const std::string& bytes) {
    if (master_fd_ == -1) {
        return false;
    }
    std::size_t done = 0;
    while (done < bytes.size()) {
        ssize_t written = ::write(master_fd_, bytes.data() + done, bytes.size() - done);
        if (written < 0 && errno == EINTR) {
            continue;
        }
        if (written <= 0) {
            last_error_ = std::string("write: ") + std::strerror(errno);
            log_error("pty", last_error_);
            return false;
        }
        done += static_cast<std::size_t>(written);
    }
    return true;
}

int PosixPty::read(char* buffer, int capacity) {
    if (master_fd_ == -1 || capacity <= 0) {
        return -1;
    }
    struct pollfd watched[2] = {{master_fd_, POLLIN, 0}, {wake_read_fd_, POLLIN, 0}};
    while (true) {
        int ready = poll(watched, 2, -1);
        if (ready < 0 && errno == EINTR) {
            continue;
        }
        if (ready < 0) {
            return -1;
        }
        if ((watched[0].revents & (POLLIN | POLLHUP)) != 0) {
            ssize_t received = ::read(master_fd_, buffer, static_cast<std::size_t>(capacity));
            if (received > 0) {
                return static_cast<int>(received);
            }
            if (received < 0 && errno == EINTR) {
                continue;
            }
            return 0;  // EIO or end of file: the child closed its side
        }
        if ((watched[1].revents & POLLIN) != 0) {
            return 0;  // disconnect()
        }
        if ((watched[0].revents & (POLLERR | POLLNVAL)) != 0) {
            return -1;
        }
    }
}

bool PosixPty::resize(int columns, int rows) {
    if (master_fd_ == -1 || !size_is_valid(columns, rows)) {
        return false;
    }
    struct winsize size = {};
    size.ws_col = static_cast<unsigned short>(columns);
    size.ws_row = static_cast<unsigned short>(rows);
    if (ioctl(master_fd_, TIOCSWINSZ, &size) != 0) {
        last_error_ = std::string("TIOCSWINSZ: ") + std::strerror(errno);
        log_error("pty", last_error_);
        return false;
    }
    return true;
}

void PosixPty::disconnect() {
    if (wake_write_fd_ == -1) {
        return;
    }
    const char wake = 'x';
    if (::write(wake_write_fd_, &wake, 1) != 1) {
        log_error("pty", "disconnect could not wake the reader");
    }
}

bool PosixPty::wait_for_process_exit(unsigned timeout_milliseconds) {
    if (child_ <= 0 || child_exited_) {
        return true;
    }
    std::chrono::steady_clock::time_point deadline =
        std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_milliseconds);
    while (true) {
        int status = 0;
        pid_t result = waitpid(child_, &status, WNOHANG);
        if (result == child_ || (result < 0 && errno != EINTR)) {
            child_exited_ = true;
            return true;
        }
        if (std::chrono::steady_clock::now() >= deadline) {
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

void PosixPty::close() {
    if (master_fd_ != -1) {
        ::close(master_fd_);
        master_fd_ = -1;
    }
    if (child_ > 0 && !child_exited_) {
        kill(child_, SIGHUP);
        if (!wait_for_process_exit(500)) {
            kill(child_, SIGKILL);
            waitpid(child_, nullptr, 0);
            child_exited_ = true;
        }
    }
    child_ = -1;
    if (wake_read_fd_ != -1) {
        ::close(wake_read_fd_);
        wake_read_fd_ = -1;
    }
    if (wake_write_fd_ != -1) {
        ::close(wake_write_fd_);
        wake_write_fd_ = -1;
    }
}

const std::string& PosixPty::last_error() const { return last_error_; }

}  // namespace witty
