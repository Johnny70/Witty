// MODULE: app/paint_gate
// RESPONSIBILITY: Implementation of PaintGate.
// DEPENDS ON: app/paint_gate.h
// EXPOSES: see paint_gate.h
#include "app/paint_gate.h"

namespace witty {

bool PaintGate::allow_paint(bool synchronized, std::uint64_t now_ms) {
    if (!synchronized) {
        holding_ = false;
        return true;
    }
    if (!holding_) {
        holding_ = true;
        hold_started_ms_ = now_ms;
    }
    return now_ms - hold_started_ms_ >= kSynchronizedOutputTimeoutMs;
}

}  // namespace witty
