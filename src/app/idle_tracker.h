// MODULE: app/idle_tracker
// RESPONSIBILITY: Decide from the time of the latest keypress or mouse use whether the screensaver should run.
// DEPENDS ON: standard library
// EXPOSES: IdleTracker
#pragma once

#include <cstdint>

namespace witty {

class IdleTracker {
public:
    // `minutes` 0 = the screensaver is off.
    void set_minutes(int minutes);

    // The user did something. Returns true when the screensaver was running, so the caller can swallow that input.
    bool note_activity(std::uint64_t now_ms);

    // True once `minutes` have passed without activity. Stays true until note_activity.
    bool is_idle(std::uint64_t now_ms) const;

private:
    int minutes_ = 0;
    std::uint64_t last_activity_ms_ = 0;
};

}  // namespace witty
