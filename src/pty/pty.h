// MODULE: pty/pty
// RESPONSIBILITY: The platform-independent pseudo terminal: start a program attached to it and move bytes.
// DEPENDS ON: standard library
// EXPOSES: PtyConfig, Pty, create_pty
#pragma once

#include <memory>
#include <string>

namespace witty {

struct PtyConfig {
    int columns = 0;
    int rows = 0;
    std::string command_line;       // UTF-8, full command line, program path first
    std::string working_directory;  // UTF-8, empty = the folder of this process
};

// Shutdown contract: call disconnect() to unblock a reader thread, join that thread,
// then call close() (the destructor also closes).
class Pty {
public:
    virtual ~Pty() = default;

    // Returns false and sets last_error() on failure (also logged). The Pty is then closed.
    virtual bool start(const PtyConfig& config) = 0;
    virtual bool write(const std::string& bytes) = 0;
    // Blocks. Returns bytes read (>0), 0 when the pty closed, -1 on error.
    virtual int read(char* buffer, int capacity) = 0;
    virtual bool resize(int columns, int rows) = 0;
    virtual void disconnect() = 0;
    // Waits up to `timeout_milliseconds` for the child process to end. True once it has ended.
    // The output pipe may stay open after the child ends, so a reader cannot rely on end-of-file.
    virtual bool wait_for_process_exit(unsigned timeout_milliseconds) = 0;
    virtual void close() = 0;
    virtual const std::string& last_error() const = 0;
};

// The pty of this platform (ConPTY on Windows).
std::unique_ptr<Pty> create_pty();

}  // namespace witty
