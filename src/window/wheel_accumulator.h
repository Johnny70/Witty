// MODULE: window/wheel_accumulator
// RESPONSIBILITY: Turn raw wheel deltas into whole notches, keeping the remainder.
// DEPENDS ON: standard library
// EXPOSES: WheelAccumulator
#pragma once

namespace witty {

class WheelAccumulator {
public:
    // `delta_per_notch` is 120 on Windows (WHEEL_DELTA). Positive delta = away from user.
    explicit WheelAccumulator(int delta_per_notch) : delta_per_notch_(delta_per_notch) {}

    // Returns the whole notches completed by adding `delta` (negative towards the user).
    int add(int delta) {
        remainder_ += delta;
        int notches = remainder_ / delta_per_notch_;
        remainder_ -= notches * delta_per_notch_;
        return notches;
    }

private:
    int delta_per_notch_;
    int remainder_ = 0;
};

}  // namespace witty
