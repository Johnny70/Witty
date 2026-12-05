// MODULE: remote/request_mailbox
// RESPONSIBILITY: Hand request lines from the pipe thread to the UI thread and the replies back.
// DEPENDS ON: standard library
// EXPOSES: RequestMailbox
#pragma once

#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <utility>

namespace witty {

class RequestMailbox {
public:
    // `notify` is called on the submitting thread after a request was queued and must only post
    // a message to the UI thread. Set it before the first submit().
    explicit RequestMailbox(std::function<void()> notify) : notify_(std::move(notify)) {}

    // Called from the pipe thread. Blocks until the UI thread answered or `timeout_milliseconds`
    // passed; on timeout returns a JSON error reply and the request is dropped unexecuted.
    std::string submit(const std::string& line, unsigned timeout_milliseconds);

    // Called from the UI thread. Runs `execute` for every waiting request, in arrival order.
    // Returns the number of requests executed.
    size_t answer_pending(const std::function<std::string(const std::string&)>& execute);

private:
    struct Slot {
        std::string line;
        std::string reply;
        bool answered = false;
        bool abandoned = false;
    };

    std::function<void()> notify_;
    std::mutex mutex_;
    std::condition_variable answered_;
    std::deque<std::shared_ptr<Slot>> waiting_;
};

}  // namespace witty
