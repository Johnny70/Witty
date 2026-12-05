// MODULE: vt/screen_text
// RESPONSIBILITY: Writing characters into the grid: narrow, wide and combining characters.
// DEPENDS ON: vt/screen.h, vt/char_width.h
// EXPOSES: see screen.h (put_codepoint)
#include "vt/char_width.h"
#include "vt/screen.h"

namespace witty {

// If the cell at (column, row) is half of a wide character, blanks the other half.
void Screen::blank_other_half(int column, int row) {
    Cell& cell = mutable_cell(column, row);
    if (cell.wide && column + 1 < columns_) {
        mutable_cell(column + 1, row) = blank_cell();
    } else if (cell.continuation && column > 0) {
        mutable_cell(column - 1, row) = blank_cell();
    }
}

// Joins `mark` to the character written last: the cell left of the cursor, or the cursor cell
// itself while a wrap is pending. Its first half when that cell is the end of a wide character.
void Screen::put_combining(char32_t mark) {
    int column = wrap_pending_ ? cursor_column_ : cursor_column_ - 1;
    if (column < 0) {
        return;
    }
    if (mutable_cell(column, cursor_row_).continuation && column > 0) {
        --column;
    }
    Cell& base = mutable_cell(column, cursor_row_);
    for (char32_t& slot : base.combining) {
        if (slot == 0) {
            slot = mark;
            return;
        }
    }
}

void Screen::put_wide(char32_t codepoint) {
    if (wrap_pending_) {
        mutable_cell(columns_ - 1, cursor_row_).wrapped = true;
        carriage_return();
        line_feed();
    }
    if (cursor_column_ == columns_ - 1) {
        if (!modes_.autowrap) {
            return;  // no room for two cells and no wrapping
        }
        blank_other_half(cursor_column_, cursor_row_);
        mutable_cell(cursor_column_, cursor_row_) = blank_cell();
        mutable_cell(cursor_column_, cursor_row_).wrapped = true;
        carriage_return();
        line_feed();
    }
    blank_other_half(cursor_column_, cursor_row_);
    blank_other_half(cursor_column_ + 1, cursor_row_);
    Cell& first = mutable_cell(cursor_column_, cursor_row_);
    first = Cell{};
    first.codepoint = codepoint;
    first.style = style_;
    first.hyperlink = current_hyperlink_;
    first.wide = true;
    Cell& second = mutable_cell(cursor_column_ + 1, cursor_row_);
    second = Cell{};
    second.style = style_;
    second.hyperlink = current_hyperlink_;
    second.continuation = true;
    last_codepoint_ = codepoint;
    if (cursor_column_ + 1 == columns_ - 1) {
        cursor_column_ = columns_ - 1;
        wrap_pending_ = modes_.autowrap;
    } else {
        cursor_column_ += 2;
    }
}

void Screen::put_codepoint(char32_t codepoint) {
    int width = char_width(codepoint);
    if (width == 0) {
        put_combining(codepoint);
        return;
    }
    if (width == 2) {
        put_wide(codepoint);
        return;
    }
    if (wrap_pending_) {
        mutable_cell(columns_ - 1, cursor_row_).wrapped = true;
        carriage_return();
        line_feed();
    }
    blank_other_half(cursor_column_, cursor_row_);
    Cell& target = mutable_cell(cursor_column_, cursor_row_);
    target = Cell{};
    target.codepoint = codepoint;
    target.style = style_;
    target.hyperlink = current_hyperlink_;
    last_codepoint_ = codepoint;
    if (cursor_column_ == columns_ - 1) {
        wrap_pending_ = modes_.autowrap;
    } else {
        ++cursor_column_;
    }
}

}  // namespace witty
