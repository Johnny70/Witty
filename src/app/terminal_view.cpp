// MODULE: app/terminal_view
// RESPONSIBILITY: Implementation of TerminalView.
// DEPENDS ON: app/terminal_view.h
// EXPOSES: see terminal_view.h
#include "app/terminal_view.h"

#include <algorithm>

namespace witty {

int TerminalView::view_offset() const { return offset_; }

const Selection& TerminalView::selection() const { return selection_; }

void TerminalView::scroll_by(const Screen& screen, int lines) {
    offset_ = std::clamp(offset_ + lines, 0, screen.scrollback_lines());
}

void TerminalView::scroll_page(const Screen& screen, int direction) {
    scroll_by(screen, direction * std::max(1, screen.rows() - 1));
}

void TerminalView::scroll_to_bottom() { offset_ = 0; }

void TerminalView::sync_with_screen(const Screen& screen) {
    std::int64_t pushed = screen.scrollback_pushed_total() - seen_pushed_total_;
    std::int64_t trimmed = screen.scrollback_trimmed_total() - seen_trimmed_total_;
    seen_pushed_total_ = screen.scrollback_pushed_total();
    seen_trimmed_total_ = screen.scrollback_trimmed_total();
    if (screen.reflow_count() != seen_reflow_count_) {
        // The history was rebuilt: old line numbers no longer point at the same content.
        seen_reflow_count_ = screen.reflow_count();
        offset_ = 0;
        selection_.clear();
        return;
    }
    if (offset_ > 0) {
        offset_ += static_cast<int>(pushed);
    }
    offset_ = std::clamp(offset_, 0, screen.scrollback_lines());
    selection_.shift_lines(-static_cast<int>(trimmed));
}

LinePoint TerminalView::point_at(const Screen& screen, int column, int row) const {
    int clamped_column = std::clamp(column, 0, screen.columns() - 1);
    int clamped_row = std::clamp(row, 0, screen.rows() - 1);
    return LinePoint{screen.scrollback_lines() - offset_ + clamped_row, clamped_column};
}

void TerminalView::begin_selection(LinePoint point, bool rectangular) {
    selection_.start(point, rectangular);
}

void TerminalView::select_range(LinePoint first, LinePoint last) { selection_.select_range(first, last); }

void TerminalView::scroll_top_to_line(const Screen& screen, int line) {
    offset_ = std::clamp(screen.scrollback_lines() - line, 0, screen.scrollback_lines());
}

void TerminalView::scroll_to_show_line(const Screen& screen, int line) {
    int top_visible = screen.scrollback_lines() - offset_;
    if (line >= top_visible && line < top_visible + screen.rows()) {
        return;
    }
    scroll_top_to_line(screen, line - screen.rows() / 2);
}

void TerminalView::extend_selection(LinePoint point) { selection_.extend(point); }

void TerminalView::clear_selection() { selection_.clear(); }

}  // namespace witty
