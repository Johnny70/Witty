// MODULE: vt/cell_text
// RESPONSIBILITY: The text of one cell as UTF-8, for copying and for remote get-text.
// DEPENDS ON: vt/cell.h
// EXPOSES: append_cell_text
#pragma once

#include <string>

#include "vt/cell.h"

namespace witty {

// Appends the character and its combining marks. The empty second half of a wide character
// appends nothing, so a wide character is written once.
void append_cell_text(std::string& output, const Cell& cell);

}  // namespace witty
