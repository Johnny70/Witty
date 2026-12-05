// MODULE: vt/selection_text
// RESPONSIBILITY: Implementation of selected text extraction.
// DEPENDS ON: vt/selection_text.h
// EXPOSES: see selection_text.h
#include "vt/selection_text.h"

#include <algorithm>

#include "vt/cell_text.h"

namespace witty {

namespace {

bool continues_on_next_line(const Screen& screen, int line) {
    return screen.line_cell(line, screen.columns() - 1).wrapped;
}

std::string line_text(const Screen& screen, int line, int first_column, int last_column) {
    bool reaches_line_end = last_column >= screen.columns() - 1;
    last_column = std::min(last_column, screen.columns() - 1);
    bool keep_trailing_spaces = continues_on_next_line(screen, line);
    while (reaches_line_end && !keep_trailing_spaces && last_column >= first_column &&
           screen.line_cell(line, last_column).codepoint == U' ') {
        --last_column;
    }
    std::string text;
    for (int column = first_column; column <= last_column; ++column) {
        append_cell_text(text, screen.line_cell(line, column));
    }
    return text;
}

std::string rectangle_text(const Screen& screen, const Selection& selection) {
    LinePoint top_left = selection.top_left();
    LinePoint bottom_right = selection.bottom_right();
    std::string text;
    for (int line = top_left.line; line <= bottom_right.line; ++line) {
        if (line != top_left.line) {
            text.push_back('\n');
        }
        std::string row = line_text(screen, line, top_left.column, bottom_right.column);
        while (!row.empty() && row.back() == ' ') {
            row.pop_back();
        }
        text += row;
    }
    return text;
}

}  // namespace

std::string selected_text(const Screen& screen, const Selection& selection) {
    if (!selection.active()) {
        return "";
    }
    if (selection.rectangular()) {
        return rectangle_text(screen, selection);
    }
    LinePoint first = selection.first();
    LinePoint last = selection.last();
    std::string text;
    for (int line = first.line; line <= last.line; ++line) {
        int first_column = (line == first.line) ? first.column : 0;
        int last_column = (line == last.line) ? last.column : screen.columns() - 1;
        if (line != first.line && !continues_on_next_line(screen, line - 1)) {
            text.push_back('\n');
        }
        text += line_text(screen, line, first_column, last_column);
    }
    return text;
}

}  // namespace witty
