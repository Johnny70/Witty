// MODULE: vt/graphics/graphics_delete
// RESPONSIBILITY: Execute the delete action (a=d) of the Kitty graphics protocol.
// DEPENDS ON: vt/screen.h, vt/csi_sequence.h (ReplySink), vt/graphics/graphics_command.h
// EXPOSES: delete_graphics
#pragma once

#include "vt/csi_sequence.h"
#include "vt/graphics/graphics_command.h"
#include "vt/screen.h"

namespace witty {

// Targets a/A (all), i/I (image id), n/N (image number), c/C (cursor cell), z/Z (z-index),
// p/P (cell x,y), x/X (column x), y/Y (row y);
// the upper case letters also free image data that no placement uses. Others reply EINVAL.
void delete_graphics(Screen& screen, const GraphicsCommand& command, const ReplySink& reply);

}  // namespace witty
