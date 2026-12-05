// MODULE: app/idle_tracker
// RESPONSIBILITY: Implementation of IdleTracker.
// DEPENDS ON: app/idle_tracker.h
// EXPOSES: see idle_tracker.h
#include "app/idle_tracker.h"

namespace witty {

namespace {
constexpr std::uint64_t kMillisecondsPerMinute = 60000;
}

void IdleTracker::set_minutes(int minutes) { minutes_ = minutes; }

bool IdleTracker::note_activity(std::uint64_t now_ms) {
    bool was_running = is_idle(now_ms);
    last_activity_ms_ = now_ms;
    return was_running;
}

bool IdleTracker::is_idle(std::uint64_t now_ms) const {
    if (minutes_ <= 0) {
        return false;
    }
    return now_ms - last_activity_ms_ >= static_cast<std::uint64_t>(minutes_) * kMillisecondsPerMinute;
}

}  // namespace witty
