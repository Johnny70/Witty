// MODULE: app/pane_text
// RESPONSIBILITY: The text of a screen (history, visible rows, or both) as UTF-8 for remote get-text.
// DEPENDS ON: vt/screen.h, remote/remote_request.h (TextExtent)
// EXPOSES: pane_text
#pragma once

#include <string>

#include "remote/remote_request.h"
#include "vt/screen.h"

namespace witty {

// Rows are joined with \n and lose their trailing blanks; rows that continue on the next row by
// autowrap are joined without \n and keep their blanks. Scrollback is empty on the alternate screen.
std::string pane_text(const Screen& screen, TextExtent extent);

}  // namespace witty
