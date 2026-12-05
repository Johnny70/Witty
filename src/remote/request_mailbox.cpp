// MODULE: remote/request_mailbox
// RESPONSIBILITY: Implementation of RequestMailbox.
// DEPENDS ON: remote/request_mailbox.h, remote/json_text.h
// EXPOSES: see request_mailbox.h
#include "remote/request_mailbox.h"

#include <chrono>
#include <vector>

#include "remote/json_text.h"

namespace witty {

std::string RequestMailbox::submit(const std::string& line, unsigned timeout_milliseconds) {
    auto slot = std::make_shared<Slot>();
    slot->line = line;
    std::unique_lock<std::mutex> lock(mutex_);
    waiting_.push_back(slot);
    lock.unlock();
    notify_();
    lock.lock();
    bool in_time = answered_.wait_for(lock, std::chrono::milliseconds(timeout_milliseconds),
                                      [&] { return slot->answered; });
    if (!in_time) {
        slot->abandoned = true;
        return json_error_reply("timeout: the terminal did not answer");
    }
    return slot->reply;
}

size_t RequestMailbox::answer_pending(const std::function<std::string(const std::string&)>& execute) {
    std::vector<std::shared_ptr<Slot>> taken;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        taken.assign(waiting_.begin(), waiting_.end());
        waiting_.clear();
    }
    size_t executed = 0;
    for (const std::shared_ptr<Slot>& slot : taken) {
        bool abandoned = false;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            abandoned = slot->abandoned;
        }
        if (abandoned) {
            continue;  // the client gave up, do not run its command
        }
        std::string reply = execute(slot->line);
        {
            std::lock_guard<std::mutex> lock(mutex_);
            slot->reply = reply;
            slot->answered = true;
        }
        answered_.notify_all();
        ++executed;
    }
    return executed;
}

}  // namespace witty
