// MODULE: app/pane_text
// RESPONSIBILITY: Implementation of pane_text.
// DEPENDS ON: app/pane_text.h, find/line_chars.h, vt/cell_text.h
// EXPOSES: see pane_text.h
#include "app/pane_text.h"

#include "find/line_chars.h"
#include "vt/cell_text.h"

namespace witty {

namespace {

std::string row_text(const Screen& screen, int line) {
    std::string text;
    for (int column = 0; column < screen.columns(); ++column) {
        append_cell_text(text, screen.line_cell(line, column));
    }
    return text;
}

void trim_trailing_blanks(std::string& text) {
    while (!text.empty() && text.back() == ' ') {
        text.pop_back();
    }
}

}  // namespace

std::string pane_text(const Screen& screen, TextExtent extent) {
    int history = screen.scrollback_lines();
    int first_line = extent == TextExtent::Screen ? history : 0;
    int end_line = extent == TextExtent::Scrollback ? history : history + screen.rows();
    std::string text;
    for (int line = first_line; line < end_line; ++line) {
        std::string row = row_text(screen, line);
        bool continues = line_continues(screen, line);
        if (!continues) {
            trim_trailing_blanks(row);
        }
        text += row;
        if (!continues && line + 1 < end_line) {
            text += "\n";
        }
    }
    return text;
}

}  // namespace witty
