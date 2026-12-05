// MODULE: vt/screen_edit
// RESPONSIBILITY: Erase, insert, delete and scroll operations for Screen.
// DEPENDS ON: vt/screen.h
// EXPOSES: see screen.h (editing section)
#include <algorithm>
#include <utility>

#include "vt/screen.h"

namespace witty {

void Screen::clear_cells(int row, int first_column, int last_column) {
    // Clearing one half of a wide character must not leave the other half behind.
    if (first_column > 0 && cell_at(first_column, row).continuation) {
        mutable_cell(first_column - 1, row) = blank_cell();
    }
    if (last_column < columns_ - 1 && cell_at(last_column, row).wide) {
        mutable_cell(last_column + 1, row) = blank_cell();
    }
    for (int column = first_column; column <= last_column; ++column) {
        mutable_cell(column, row) = blank_cell();
    }
}

void Screen::shift_rows_up(int first_row, int last_row, int count) {
    int shift = std::min(count, last_row - first_row + 1);
    for (int row = first_row; row + shift <= last_row; ++row) {
        for (int column = 0; column < columns_; ++column) {
            mutable_cell(column, row) = cell_at(column, row + shift);
        }
    }
    for (int row = last_row - shift + 1; row <= last_row; ++row) {
        clear_cells(row, 0, columns_ - 1);
    }
}

void Screen::shift_rows_down(int first_row, int last_row, int count) {
    int shift = std::min(count, last_row - first_row + 1);
    for (int row = last_row; row - shift >= first_row; --row) {
        for (int column = 0; column < columns_; ++column) {
            mutable_cell(column, row) = cell_at(column, row - shift);
        }
    }
    for (int row = first_row; row < first_row + shift; ++row) {
        clear_cells(row, 0, columns_ - 1);
    }
}

void Screen::erase_display(int mode) {
    if (mode == 0) {
        clear_cells(cursor_row_, cursor_column_, columns_ - 1);
        for (int row = cursor_row_ + 1; row < rows_; ++row) {
            clear_cells(row, 0, columns_ - 1);
        }
    } else if (mode == 1) {
        for (int row = 0; row < cursor_row_; ++row) {
            clear_cells(row, 0, columns_ - 1);
        }
        clear_cells(cursor_row_, 0, cursor_column_);
    } else if (mode == 2 || mode == 3) {
        for (int row = 0; row < rows_; ++row) {
            clear_cells(row, 0, columns_ - 1);
        }
        graphics_.delete_all_placements();
        graphics_.free_unused_images();
        if (mode == 3) {
            scrollback_.clear();
        }
    }
}

void Screen::erase_line(int mode) {
    if (mode == 0) {
        clear_cells(cursor_row_, cursor_column_, columns_ - 1);
    } else if (mode == 1) {
        clear_cells(cursor_row_, 0, cursor_column_);
    } else if (mode == 2) {
        clear_cells(cursor_row_, 0, columns_ - 1);
    }
}

void Screen::erase_characters(int count) {
    int last_column = std::min(columns_ - 1, cursor_column_ + count - 1);
    clear_cells(cursor_row_, cursor_column_, last_column);
}

void Screen::repeat_last_character(int count) {
    if (last_codepoint_ == 0) {
        return;
    }
    for (int repeat = 0; repeat < count; ++repeat) {
        put_codepoint(last_codepoint_);
    }
}

void Screen::insert_characters(int count) {
    int shift = std::min(count, columns_ - cursor_column_);
    for (int column = columns_ - 1; column - shift >= cursor_column_; --column) {
        mutable_cell(column, cursor_row_) = cell_at(column - shift, cursor_row_);
    }
    clear_cells(cursor_row_, cursor_column_, cursor_column_ + shift - 1);
}

void Screen::delete_characters(int count) {
    int shift = std::min(count, columns_ - cursor_column_);
    for (int column = cursor_column_; column + shift < columns_; ++column) {
        mutable_cell(column, cursor_row_) = cell_at(column + shift, cursor_row_);
    }
    clear_cells(cursor_row_, columns_ - shift, columns_ - 1);
}

void Screen::insert_lines(int count) {
    if (cursor_row_ < scroll_top_ || cursor_row_ > scroll_bottom_) {
        return;
    }
    move_images_with_rows(cursor_row_, scroll_bottom_, count, scrollback_pushed_total());
    shift_rows_down(cursor_row_, scroll_bottom_, count);
    carriage_return();
}

void Screen::delete_lines(int count) {
    if (cursor_row_ < scroll_top_ || cursor_row_ > scroll_bottom_) {
        return;
    }
    move_images_with_rows(cursor_row_, scroll_bottom_, -count, scrollback_pushed_total());
    shift_rows_up(cursor_row_, scroll_bottom_, count);
    carriage_return();
}

void Screen::normalize_rows() {
    if (first_row_ == 0) {
        return;
    }
    std::rotate(cells_.begin(), cells_.begin() + static_cast<std::ptrdiff_t>(first_row_) * columns_, cells_.end());
    first_row_ = 0;
}

void Screen::move_images_with_rows(int top, int bottom, int move_rows, std::int64_t pushed_before) {
    if (graphics_.placements().empty()) {
        return;
    }
    int pushed_lines = static_cast<int>(scrollback_pushed_total() - pushed_before);
    graphics_.move_region(pushed_before, rows_, top, bottom, move_rows, pushed_lines);
}

void Screen::scroll_up(int count) {
    std::int64_t pushed_before = scrollback_pushed_total();
    bool whole_screen_by_one = count == 1 && scroll_top_ == 0 && scroll_bottom_ == rows_ - 1;
    if (whole_screen_by_one) {
        // Fast path for the common case (output at the bottom line): the top row becomes the bottom row.
        auto top_row = cells_.begin() + static_cast<std::ptrdiff_t>(first_row_) * columns_;
        if (!alternate_active_) {
            scrollback_.push_line(std::vector<Cell>(top_row, top_row + columns_));
        }
        std::fill(top_row, top_row + columns_, blank_cell());
        first_row_ = (first_row_ + 1) % rows_;
        if (alternate_active_) {  // the primary screen's lines keep their row ids in the scrollback
            move_images_with_rows(0, rows_ - 1, -1, pushed_before);
        }
        return;
    }
    if (scroll_top_ == 0 && !alternate_active_) {
        int saved_rows = std::min(count, scroll_bottom_ + 1);
        for (int row = 0; row < saved_rows; ++row) {
            std::vector<Cell> saved_line;
            saved_line.reserve(static_cast<size_t>(columns_));
            for (int column = 0; column < columns_; ++column) {
                saved_line.push_back(cell_at(column, row));
            }
            scrollback_.push_line(std::move(saved_line));
        }
    }
    shift_rows_up(scroll_top_, scroll_bottom_, count);
    bool whole_screen_into_history = scroll_top_ == 0 && scroll_bottom_ == rows_ - 1 && !alternate_active_;
    if (!whole_screen_into_history) {
        move_images_with_rows(scroll_top_, scroll_bottom_, -count, pushed_before);
    }
}

void Screen::scroll_down(int count) {
    move_images_with_rows(scroll_top_, scroll_bottom_, count, scrollback_pushed_total());
    shift_rows_down(scroll_top_, scroll_bottom_, count);
}

bool Screen::set_scroll_region(int top, int bottom) {
    if (top < 0 || top >= bottom || bottom >= rows_) {
        return false;
    }
    scroll_top_ = top;
    scroll_bottom_ = bottom;
    return true;
}

}  // namespace witty
