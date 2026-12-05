// MODULE: vt/osc_handler
// RESPONSIBILITY: Execute one OSC string (titles, directory, hyperlinks, colors, clipboard) on a Screen.
// DEPENDS ON: vt/screen.h, vt/csi_sequence.h (ReplySink)
// EXPOSES: handle_osc
#pragma once

#include <string>

#include "vt/csi_sequence.h"
#include "vt/screen.h"

namespace witty {

// `text` is the OSC string without ESC ] and the terminator, e.g. "0;my title".
// Handled: 0 and 2 (title; 1 icon name is ignored), 7 (working directory), 8 (hyperlink),
// 10/11/12 with "?" (replies with the default foreground/background/cursor color),
// 52 (clipboard WRITE only; a "?" read request is ignored). Everything else is ignored.
void handle_osc(Screen& screen, const std::string& text, const ReplySink& reply);

}  // namespace witty
