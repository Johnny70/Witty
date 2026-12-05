// MODULE: find/line_chars
// RESPONSIBILITY: One screen line as a list of characters with the columns each one covers.
// DEPENDS ON: vt/screen.h, vt/selection.h
// EXPOSES: TextChar, line_chars, line_continues, logical_line_start, logical_line_end
#pragma once

#include <vector>

#include "vt/screen.h"
#include "vt/selection.h"

namespace witty {

// One character of a line. A wide character covers two columns; its blank second cell is not listed.
struct TextChar {
    char32_t codepoint = U' ';
    LinePoint first;  // position of its first cell
    LinePoint last;   // position of its last cell
};

// Every character of absolute line `line` (blank cells are U' '). Combining marks are not listed.
// Empty when `line` is outside the history and the screen.
std::vector<TextChar> line_chars(const Screen& screen, int line);

// True when the line continues on the next row because of autowrap.
bool line_continues(const Screen& screen, int line);

// First and last row of the wrapped chain of rows that `line` belongs to.
int logical_line_start(const Screen& screen, int line);
int logical_line_end(const Screen& screen, int line);

}  // namespace witty
