// MODULE: vt/selection_text
// RESPONSIBILITY: Extract the selected text of a Screen (scrollback included) as UTF-8.
// DEPENDS ON: vt/screen.h, vt/selection.h, vt/utf8_encoder.h
// EXPOSES: selected_text
#pragma once

#include <string>

#include "vt/screen.h"
#include "vt/selection.h"

namespace witty {

// Lines are joined with "\n". Trailing blanks are removed from every line whose selection
// reaches the end of the line. Returns an empty string when the selection is not active.
// Rows that continue by autowrap are joined without a line break. A rectangular selection gives the
// block between its corners, one line per row, with trailing blanks removed from each line.
std::string selected_text(const Screen& screen, const Selection& selection);

}  // namespace witty
