// MODULE: pty/pty_reader
// RESPONSIBILITY: Implementation of the pty reader thread.
// DEPENDS ON: pty/pty_reader.h
// EXPOSES: see pty_reader.h
#include "pty/pty_reader.h"

#include <utility>

namespace witty {

namespace {
constexpr int kReadChunkBytes = 4096;
}

PtyReader::PtyReader(Pty& pty, ByteQueue& queue, std::function<void()> on_data,
                     std::function<void()> on_closed)
    : pty_(pty),
      queue_(queue),
      on_data_(std::move(on_data)),
      on_closed_(std::move(on_closed)) {}

PtyReader::~PtyReader() { join(); }

void PtyReader::start() { thread_ = std::thread([this] { run(); }); }

void PtyReader::join() {
    if (thread_.joinable()) {
        thread_.join();
    }
}

void PtyReader::run() {
    char chunk[kReadChunkBytes];
    while (true) {
        int received = pty_.read(chunk, kReadChunkBytes);
        if (received <= 0) {
            break;
        }
        queue_.push(chunk, static_cast<size_t>(received));
        on_data_();
    }
    on_closed_();
}

}  // namespace witty
