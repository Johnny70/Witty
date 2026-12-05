// MODULE: render/cursor_painter
// RESPONSIBILITY: Decide whether the cursor is drawn and draw the underline and bar cursor shapes.
// DEPENDS ON: render/frame_painter.h, render/painter.h
// EXPOSES: paint_thin_cursor
#pragma once

#include "render/cursor_visibility.h"
#include "render/frame_painter.h"
#include "render/painter.h"

namespace witty {

// Draws the cursor as an underline or a vertical bar when the screen asked for one of those
// shapes. The block shape is drawn by inverting its cell (frame_painter), so this does nothing for it.
void paint_thin_cursor(const Painter& painter, const FrameView& view);

}  // namespace witty
