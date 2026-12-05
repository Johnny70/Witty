// MODULE: vt/reflow
// RESPONSIBILITY: Re-wraps terminal lines to a new width, joining rows marked as wrapped.
// DEPENDS ON: vt/cell.h
// EXPOSES: ReflowResult, reflow_lines
#pragma once

#include <vector>

#include "vt/cell.h"

namespace witty {

struct ReflowResult {
    std::vector<std::vector<Cell>> lines;  // every line is exactly `new_columns` cells wide
    int cursor_line = 0;
    int cursor_column = 0;
    int anchor_line = 0;  // where the input line `anchor_line` starts (or the row holding it)
};

// `lines` are rows of any width, oldest first. A row whose last cell has `wrapped` continues on the
// next row; such rows are joined into one logical line and cut again at `new_columns` (a wide
// character is never split: the row is padded and marked as wrapped). Trailing default blank cells
// of a logical line are dropped, but not the cells up to the cursor. Empty logical lines after the
// cursor line are dropped. The cursor column is kept inside 0..new_columns-1.
// Throws std::invalid_argument when new_columns < 2 or the cursor or anchor is outside `lines`.
// `anchor_line` is a line the caller wants to find again (the top of the visible screen).
ReflowResult reflow_lines(const std::vector<std::vector<Cell>>& lines, int cursor_line,
                          int cursor_column, int anchor_line, int new_columns);

}  // namespace witty
