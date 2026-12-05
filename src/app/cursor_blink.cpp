// MODULE: app/cursor_blink
// RESPONSIBILITY: Implementation of cursor_blink_visible.
// DEPENDS ON: app/cursor_blink.h
// EXPOSES: see cursor_blink.h
#include "app/cursor_blink.h"

namespace witty {

bool cursor_blink_visible(std::uint64_t now_ms) {
    return (now_ms / kCursorBlinkHalfPeriodMs) % 2 == 0;
}

}  // namespace witty
