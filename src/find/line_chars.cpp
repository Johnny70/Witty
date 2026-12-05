// MODULE: find/line_chars
// RESPONSIBILITY: Implementation of line_chars and the wrapped-line helpers.
// DEPENDS ON: find/line_chars.h
// EXPOSES: see line_chars.h
#include "find/line_chars.h"

namespace witty {

namespace {

int total_lines(const Screen& screen) { return screen.scrollback_lines() + screen.rows(); }

}  // namespace

std::vector<TextChar> line_chars(const Screen& screen, int line) {
    std::vector<TextChar> chars;
    if (line < 0 || line >= total_lines(screen)) {
        return chars;
    }
    for (int column = 0; column < screen.columns(); ++column) {
        Cell cell = screen.line_cell(line, column);
        if (cell.continuation) {
            continue;
        }
        TextChar entry;
        entry.codepoint = cell.codepoint;
        entry.first = LinePoint{line, column};
        entry.last = LinePoint{line, cell.wide ? column + 1 : column};
        chars.push_back(entry);
    }
    return chars;
}

bool line_continues(const Screen& screen, int line) {
    return line >= 0 && line < total_lines(screen) &&
           screen.line_cell(line, screen.columns() - 1).wrapped;
}

int logical_line_start(const Screen& screen, int line) {
    while (line > 0 && line_continues(screen, line - 1)) {
        --line;
    }
    return line;
}

int logical_line_end(const Screen& screen, int line) {
    while (line + 1 < total_lines(screen) && line_continues(screen, line)) {
        ++line;
    }
    return line;
}

}  // namespace witty
