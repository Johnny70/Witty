// MODULE: pty/posix_pty
// RESPONSIBILITY: Pty on a POSIX pseudo terminal (forkpty), for Linux.
// DEPENDS ON: pty/pty.h, POSIX, log/log.h
// EXPOSES: PosixPty
#pragma once

#include <sys/types.h>

#include <string>

#include "pty/pty.h"

namespace witty {

class PosixPty final : public Pty {
public:
    PosixPty() = default;
    ~PosixPty() override;
    PosixPty(const PosixPty&) = delete;
    PosixPty& operator=(const PosixPty&) = delete;

    bool start(const PtyConfig& config) override;
    bool write(const std::string& bytes) override;
    int read(char* buffer, int capacity) override;
    bool resize(int columns, int rows) override;
    void disconnect() override;
    bool wait_for_process_exit(unsigned timeout_milliseconds) override;
    void close() override;
    const std::string& last_error() const override;

private:
    bool fail(const std::string& step);

    int master_fd_ = -1;
    int wake_read_fd_ = -1;   // poll() in read() also watches this; disconnect() writes to wake_write_fd_
    int wake_write_fd_ = -1;
    pid_t child_ = -1;
    bool child_exited_ = false;
    std::string last_error_;
};

}  // namespace witty
