// MODULE: vt/screen_resize
// RESPONSIBILITY: Resizing a Screen: reflow of the primary screen, cropping everywhere else.
// DEPENDS ON: vt/screen.h, vt/reflow.h
// EXPOSES: see screen.h (resize)
#include <algorithm>
#include <stdexcept>

#include "vt/reflow.h"
#include "vt/screen.h"

namespace witty {

namespace {

// Copies the overlapping top-left part of `old_cells` into a new blank grid.
std::vector<Cell> cropped_grid(const std::vector<Cell>& old_cells, int old_columns, int old_rows,
                               int columns, int rows) {
    std::vector<Cell> resized(static_cast<size_t>(columns) * static_cast<size_t>(rows), Cell{});
    int shared_columns = std::min(columns, old_columns);
    int shared_rows = std::min(rows, old_rows);
    for (int row = 0; row < shared_rows; ++row) {
        for (int column = 0; column < shared_columns; ++column) {
            resized[static_cast<size_t>(row) * static_cast<size_t>(columns) +
                    static_cast<size_t>(column)] =
                old_cells[static_cast<size_t>(row) * static_cast<size_t>(old_columns) +
                          static_cast<size_t>(column)];
        }
    }
    return resized;
}

}  // namespace

// Returns false (and changes nothing) when reflow does not apply.
bool Screen::reflow_primary(int columns, int rows) {
    if (alternate_active_ || columns < 2 || !graphics_.placements().empty()) {
        return false;
    }
    std::vector<std::vector<Cell>> lines;
    for (int line = 0; line < scrollback_.size(); ++line) {
        lines.push_back(scrollback_.line(line));
    }
    int history = scrollback_.size();
    for (int row = 0; row < rows_; ++row) {
        auto first = cells_.begin() + static_cast<std::ptrdiff_t>(row) * columns_;
        lines.emplace_back(first, first + columns_);
    }
    ReflowResult reflowed =
        reflow_lines(lines, history + cursor_row_, cursor_column_, history, columns);

    // The screen starts where its old first row went. A cursor that would fall below it pulls the
    // screen down; a cursor on the last row with nothing below it stays on the last row.
    int top = reflowed.anchor_line;
    bool nothing_below_cursor = reflowed.cursor_line == static_cast<int>(reflowed.lines.size()) - 1;
    if (reflowed.cursor_line - top > rows - 1 ||
        (cursor_row_ == rows_ - 1 && nothing_below_cursor)) {
        top = std::max(0, reflowed.cursor_line - (rows - 1));
    }
    top = std::min(top, reflowed.cursor_line);
    int cursor_screen_row = reflowed.cursor_line - top;

    std::vector<std::vector<Cell>> new_history(reflowed.lines.begin(), reflowed.lines.begin() + top);
    scrollback_.replace_lines(std::move(new_history));
    cells_.assign(static_cast<size_t>(columns) * static_cast<size_t>(rows), Cell{});
    for (int row = 0; row < rows; ++row) {
        size_t source = static_cast<size_t>(top + row);
        if (source >= reflowed.lines.size()) {
            break;
        }
        std::copy(reflowed.lines[source].begin(), reflowed.lines[source].end(),
                  cells_.begin() + static_cast<std::ptrdiff_t>(row) * columns);
    }
    cursor_row_ = cursor_screen_row;
    cursor_column_ = std::min(reflowed.cursor_column, columns - 1);
    ++reflow_count_;
    prompt_marks_.clear();
    return true;
}

void Screen::resize(int columns, int rows) {
    if (columns <= 0 || rows <= 0) {
        throw std::invalid_argument("Screen size must be positive");
    }
    normalize_rows();
    if (!reflow_primary(columns, rows)) {
        cells_ = cropped_grid(cells_, columns_, rows_, columns, rows);
        if (alternate_active_) {
            saved_primary_cells_ =
                cropped_grid(saved_primary_cells_, columns_, rows_, columns, rows);
        }
        cursor_column_ = std::min(cursor_column_, columns - 1);
        cursor_row_ = std::min(cursor_row_, rows - 1);
    }
    columns_ = columns;
    rows_ = rows;
    tab_stops_.resize(columns);
    saved_cursor_.column = std::min(saved_cursor_.column, columns - 1);
    saved_cursor_.row = std::min(saved_cursor_.row, rows - 1);
    wrap_pending_ = false;
    scroll_top_ = 0;
    scroll_bottom_ = rows - 1;
}

}  // namespace witty
