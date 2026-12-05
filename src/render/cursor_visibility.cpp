// MODULE: render/cursor_visibility
// RESPONSIBILITY: Implementation of cursor_is_shown.
// DEPENDS ON: render/cursor_visibility.h
// EXPOSES: see cursor_visibility.h
#include "render/cursor_visibility.h"

namespace witty {

bool cursor_is_shown(const FrameView& view) {
    const Screen& screen = *view.screen;
    bool blink_allows = !screen.modes().cursor_blink || view.cursor_blink_on;
    return view.view_offset == 0 && screen.cursor_visible() && blink_allows;
}

}  // namespace witty
