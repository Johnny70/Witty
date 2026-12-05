// MODULE: pty/pty_reader
// RESPONSIBILITY: Background thread that reads a Pty into a ByteQueue.
// DEPENDS ON: pty/pty.h, pty/byte_queue.h
// EXPOSES: PtyReader
#pragma once

#include <functional>
#include <thread>

#include "pty/byte_queue.h"
#include "pty/pty.h"

namespace witty {

// Callbacks run on the reader thread and must be thread-safe.
// `on_data` fires after every chunk, `on_closed` once when reading ends.
class PtyReader {
public:
    PtyReader(Pty& pty, ByteQueue& queue, std::function<void()> on_data,
              std::function<void()> on_closed);
    ~PtyReader();
    PtyReader(const PtyReader&) = delete;
    PtyReader& operator=(const PtyReader&) = delete;

    void start();
    // Waits for the thread. The Pty must have been disconnected or closed by the remote end.
    void join();

private:
    void run();

    Pty& pty_;
    ByteQueue& queue_;
    std::function<void()> on_data_;
    std::function<void()> on_closed_;
    std::thread thread_;
};

}  // namespace witty
