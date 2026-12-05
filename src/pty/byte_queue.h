// MODULE: pty/byte_queue
// RESPONSIBILITY: Thread-safe byte buffer passing pty output from reader thread to UI thread.
// DEPENDS ON: standard library
// EXPOSES: ByteQueue
#pragma once

#include <mutex>
#include <string>
#include <utility>

namespace witty {

class ByteQueue {
public:
    void push(const char* data, size_t size) {
        std::lock_guard<std::mutex> lock(mutex_);
        bytes_.append(data, size);
    }

    // Returns everything queued so far and leaves the queue empty.
    std::string take_all() {
        std::lock_guard<std::mutex> lock(mutex_);
        return std::exchange(bytes_, std::string());
    }

private:
    std::mutex mutex_;
    std::string bytes_;
};

}  // namespace witty
