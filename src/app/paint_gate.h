// MODULE: app/paint_gate
// RESPONSIBILITY: Decide when painting may happen while a program holds synchronized output (?2026).
// DEPENDS ON: standard library
// EXPOSES: PaintGate, kSynchronizedOutputTimeoutMs
#pragma once

#include <cstdint>

namespace witty {

// A program that never resets the mode must not freeze the window.
constexpr std::uint64_t kSynchronizedOutputTimeoutMs = 1000;

class PaintGate {
public:
    // `synchronized` is true while any visible screen has synchronized output on. Returns true when
    // the window may repaint now: always when not synchronized, otherwise only once the mode has
    // been on for kSynchronizedOutputTimeoutMs. `now_ms` is a monotonic clock in milliseconds.
    bool allow_paint(bool synchronized, std::uint64_t now_ms);

private:
    bool holding_ = false;
    std::uint64_t hold_started_ms_ = 0;
};

}  // namespace witty
