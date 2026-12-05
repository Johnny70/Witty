// MODULE: vt/reflow
// RESPONSIBILITY: Implementation of line re-wrapping for resize.
// DEPENDS ON: vt/reflow.h
// EXPOSES: see reflow.h
#include "vt/reflow.h"

#include <algorithm>
#include <stdexcept>

namespace witty {

namespace {

struct LogicalLine {
    std::vector<Cell> cells;
    int cursor_offset = -1;  // index of the cursor cell in `cells`, -1 when the cursor is elsewhere
    int anchor_offset = -1;  // index of the first cell of the anchor row, -1 when elsewhere
};

bool is_blank(const Cell& cell) {
    return cell.codepoint == U' ' && cell.style == Style{} && cell.hyperlink == 0 && !cell.wide &&
           !cell.continuation && cell.combining[0] == 0;
}

// Joins rows into logical lines. The flag `wrapped` is cleared here and set again when cutting.
std::vector<LogicalLine> join_rows(const std::vector<std::vector<Cell>>& rows, int cursor_line,
                                   int cursor_column, int anchor_line) {
    std::vector<LogicalLine> logical_lines;
    LogicalLine current;
    for (size_t index = 0; index < rows.size(); ++index) {
        std::vector<Cell> row = rows[index];
        bool continues = !row.empty() && row.back().wrapped && index + 1 < rows.size();
        if (static_cast<int>(index) == cursor_line) {
            current.cursor_offset = static_cast<int>(current.cells.size()) + cursor_column;
        }
        if (static_cast<int>(index) == anchor_line) {
            current.anchor_offset = static_cast<int>(current.cells.size());
        }
        if (continues && is_blank(row.back()) && !rows[index + 1].empty() &&
            rows[index + 1].front().wide) {
            row.pop_back();  // padding left because a wide character did not fit
        }
        for (Cell& cell : row) {
            cell.wrapped = false;
        }
        current.cells.insert(current.cells.end(), row.begin(), row.end());
        if (!continues) {
            logical_lines.push_back(std::move(current));
            current = LogicalLine{};
        }
    }
    return logical_lines;
}

void trim_trailing_blanks(LogicalLine& line) {
    size_t keep = line.cells.size();
    while (keep > 0 && is_blank(line.cells[keep - 1])) {
        --keep;
    }
    keep = std::max(keep, static_cast<size_t>(std::max(line.cursor_offset + 1, 0)));
    line.cells.resize(keep);
}

// Ends the row being built: pads it to `columns` and marks it as continuing on the next row.
void finish_wrapped_row(std::vector<Cell>& row, int columns, ReflowResult& result) {
    if (static_cast<int>(row.size()) < columns) {
        row.push_back(Cell{});
    }
    row.back().wrapped = true;
    row.resize(static_cast<size_t>(columns));
    result.lines.push_back(std::move(row));
    row.clear();
}

void cut_into_rows(const LogicalLine& line, int columns, ReflowResult& result) {
    bool holds_cursor = line.cursor_offset >= 0;
    bool anchor_found = line.anchor_offset < 0;
    std::vector<Cell> row;
    for (size_t index = 0; index < line.cells.size(); ++index) {
        bool takes_two = line.cells[index].wide && index + 1 < line.cells.size();
        size_t needed = takes_two ? 2 : 1;
        if (row.size() + needed > static_cast<size_t>(columns)) {
            finish_wrapped_row(row, columns, result);
        }
        if (holds_cursor && static_cast<int>(index) == line.cursor_offset) {
            result.cursor_line = static_cast<int>(result.lines.size());
            result.cursor_column = static_cast<int>(row.size());
        }
        if (!anchor_found && static_cast<int>(index) >= line.anchor_offset) {
            result.anchor_line = static_cast<int>(result.lines.size());
            anchor_found = true;
        }
        row.push_back(line.cells[index]);
        if (takes_two) {
            row.push_back(line.cells[index + 1]);
            ++index;
        }
    }
    if (!anchor_found) {
        result.anchor_line = static_cast<int>(result.lines.size());
    }
    row.resize(static_cast<size_t>(columns));
    result.lines.push_back(std::move(row));
}

}  // namespace

ReflowResult reflow_lines(const std::vector<std::vector<Cell>>& lines, int cursor_line,
                          int cursor_column, int anchor_line, int new_columns) {
    if (new_columns < 2) {
        throw std::invalid_argument("reflow_lines needs at least two columns");
    }
    if (cursor_line < 0 || cursor_line >= static_cast<int>(lines.size()) || cursor_column < 0 ||
        anchor_line < 0 || anchor_line >= static_cast<int>(lines.size())) {
        throw std::invalid_argument("reflow_lines cursor is outside the lines");
    }
    std::vector<LogicalLine> logical_lines = join_rows(lines, cursor_line, cursor_column, anchor_line);
    int last_needed = 0;
    for (size_t index = 0; index < logical_lines.size(); ++index) {
        trim_trailing_blanks(logical_lines[index]);
        if (!logical_lines[index].cells.empty() || logical_lines[index].cursor_offset >= 0 ||
            logical_lines[index].anchor_offset >= 0) {
            last_needed = static_cast<int>(index);
        }
    }
    ReflowResult result;
    for (int index = 0; index <= last_needed; ++index) {
        cut_into_rows(logical_lines[static_cast<size_t>(index)], new_columns, result);
    }
    return result;
}

}  // namespace witty
