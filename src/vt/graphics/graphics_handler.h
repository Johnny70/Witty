// MODULE: vt/graphics/graphics_handler
// RESPONSIBILITY: Execute Kitty graphics protocol commands (transmit, put, delete, query) on a Screen.
// DEPENDS ON: vt/screen.h, vt/csi_sequence.h (ReplySink), graphics_command/decoder/placement
// EXPOSES: handle_graphics_apc
#pragma once

#include <string>

#include "vt/csi_sequence.h"
#include "vt/screen.h"

namespace witty {

// `apc_text` is the whole APC string without ESC _ and the terminator, starting with 'G'.
// Other APC strings are ignored. Protocol errors are sent to the application as
// "ESC _ G i=<id>;<error> ESC \" through `reply` (the vt layer does not log).
void handle_graphics_apc(Screen& screen, const std::string& apc_text, const ReplySink& reply);

}  // namespace witty
