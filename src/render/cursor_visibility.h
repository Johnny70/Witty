// MODULE: render/cursor_visibility
// RESPONSIBILITY: Decide whether the cursor is drawn in a frame.
// DEPENDS ON: render/scene_view.h
// EXPOSES: cursor_is_shown
#pragma once

#include "render/scene_view.h"

namespace witty {

// True when the cursor is visible in this frame (not scrolled away, shown, in its blink "on" phase).
bool cursor_is_shown(const FrameView& view);

}  // namespace witty
