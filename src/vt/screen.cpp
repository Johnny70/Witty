// MODULE: vt/screen
// RESPONSIBILITY: Grid storage and cursor movement for Screen.
// DEPENDS ON: vt/screen.h
// EXPOSES: see screen.h
#include "vt/screen.h"

#include <algorithm>
#include <stdexcept>

namespace witty {

GraphicsState& Screen::graphics() { return graphics_; }
const GraphicsState& Screen::graphics() const { return graphics_; }
int Screen::cell_pixel_width() const { return cell_pixel_width_; }
int Screen::cell_pixel_height() const { return cell_pixel_height_; }

void Screen::set_cell_pixel_size(int width, int height) {
    if (width > 0 && height > 0) {
        cell_pixel_width_ = width;
        cell_pixel_height_ = height;
    }
}

Screen::Screen(int columns, int rows, int max_scrollback_lines)
    : columns_(columns),
      rows_(rows),
      tab_stops_(columns),
      scrollback_(max_scrollback_lines), scroll_bottom_(rows - 1) {
    if (columns <= 0 || rows <= 0) {
        throw std::invalid_argument("Screen size must be positive");
    }
    cells_.assign(static_cast<size_t>(columns) * static_cast<size_t>(rows), Cell{});
}

int Screen::columns() const { return columns_; }
int Screen::rows() const { return rows_; }
int Screen::cursor_column() const { return cursor_column_; }
int Screen::cursor_row() const { return cursor_row_; }
bool Screen::cursor_visible() const { return cursor_visible_; }
const Style& Screen::style() const { return style_; }
bool Screen::bracketed_paste() const { return bracketed_paste_; }
bool Screen::application_cursor_keys() const { return application_cursor_keys_; }
void Screen::set_graphics_file_reader(GraphicsFileReader reader) { graphics_file_reader_ = std::move(reader); }
const GraphicsFileReader& Screen::graphics_file_reader() const { return graphics_file_reader_; }
bool Screen::alternate_screen_active() const { return alternate_active_; }
KeyboardFlagsStack& Screen::keyboard_flags() {
    return alternate_active_ ? alternate_keyboard_flags_ : primary_keyboard_flags_;
}
const KeyboardFlagsStack& Screen::keyboard_flags() const {
    return alternate_active_ ? alternate_keyboard_flags_ : primary_keyboard_flags_;
}
int Screen::history_lines() const { return alternate_active_ ? 0 : scrollback_.size(); }
int Screen::scrollback_lines() const { return history_lines(); }
std::int64_t Screen::scrollback_pushed_total() const { return scrollback_.pushed_total(); }
std::int64_t Screen::scrollback_trimmed_total() const { return scrollback_.trimmed_total(); }
std::int64_t Screen::reflow_count() const { return reflow_count_; }

Cell Screen::line_cell(int line, int column) const {
    if (line < 0 || column < 0) {
        return Cell{};
    }
    if (line < history_lines()) {
        return scrollback_.cell_at(line, column);
    }
    int row = line - history_lines();
    if (row >= rows_ || column >= columns_) {
        return Cell{};
    }
    return cell_at(column, row);
}

const Cell& Screen::cell_at(int column, int row) const {
    if (column < 0 || column >= columns_ || row < 0 || row >= rows_) {
        throw std::out_of_range("Screen::cell_at position outside grid");
    }
    int rotated_row = row + first_row_;
    size_t physical_row = static_cast<size_t>(rotated_row >= rows_ ? rotated_row - rows_ : rotated_row);
    return cells_[physical_row * static_cast<size_t>(columns_) + static_cast<size_t>(column)];
}

Cell& Screen::mutable_cell(int column, int row) {
    return const_cast<Cell&>(cell_at(column, row));
}

Cell Screen::blank_cell() const {
    Cell blank;
    blank.style.background = style_.background;
    return blank;
}

const Theme& Screen::theme() const { return theme_; }
void Screen::set_theme(const Theme& theme) { theme_ = theme; }
void Screen::set_style(const Style& style) { style_ = style; }
void Screen::set_cursor_visible(bool visible) { cursor_visible_ = visible; }
void Screen::set_bracketed_paste(bool enabled) { bracketed_paste_ = enabled; }
void Screen::set_application_cursor_keys(bool enabled) { application_cursor_keys_ = enabled; }

void Screen::carriage_return() {
    cursor_column_ = 0;
    wrap_pending_ = false;
}

void Screen::line_feed() {
    wrap_pending_ = false;
    if (cursor_row_ == scroll_bottom_) {
        scroll_up(1);
    } else if (cursor_row_ < rows_ - 1) {
        ++cursor_row_;
    }
}

void Screen::reverse_index() {
    wrap_pending_ = false;
    if (cursor_row_ == scroll_top_) {
        scroll_down(1);
    } else if (cursor_row_ > 0) {
        --cursor_row_;
    }
}

void Screen::backspace() {
    wrap_pending_ = false;
    if (cursor_column_ > 0) {
        --cursor_column_;
    }
}

void Screen::move_cursor_to(int row, int column) {
    wrap_pending_ = false;
    cursor_row_ = std::clamp(row, 0, rows_ - 1);
    cursor_column_ = std::clamp(column, 0, columns_ - 1);
}

void Screen::move_cursor_by(int row_delta, int column_delta) {
    move_cursor_to(cursor_row_ + row_delta, cursor_column_ + column_delta);
}

void Screen::save_cursor() {
    saved_cursor_.row = cursor_row_;
    saved_cursor_.column = cursor_column_;
    saved_cursor_.style = style_;
}

void Screen::restore_cursor() {
    move_cursor_to(saved_cursor_.row, saved_cursor_.column);
    style_ = saved_cursor_.style;
}

}  // namespace witty
