// MODULE: find/word_bounds
// RESPONSIBILITY: The extent of the word or the line under a screen position (for double and triple click).
// DEPENDS ON: find/line_chars.h
// EXPOSES: TextRange, word_at, logical_line_at
#pragma once

#include "vt/screen.h"
#include "vt/selection.h"

namespace witty {

struct TextRange {
    LinePoint first;
    LinePoint last;  // included
};

// A word is a run of letters, digits, non-ASCII characters and the characters @-./_~?&=%+#:
// (so paths and URLs are one word). On other characters the run of the same kind is chosen;
// on spaces the run of spaces. Stays inside one row.
TextRange word_at(const Screen& screen, LinePoint point);

// The whole wrapped line (all rows joined by autowrap) ending at its last non-blank cell.
TextRange logical_line_at(const Screen& screen, LinePoint point);

}  // namespace witty
