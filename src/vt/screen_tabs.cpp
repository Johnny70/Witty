// MODULE: vt/screen_tabs
// RESPONSIBILITY: Horizontal tab stops of a Screen: moving between them, setting and clearing.
// DEPENDS ON: vt/screen.h
// EXPOSES: see screen.h (tab stops section)
#include "vt/screen.h"

namespace witty {

void Screen::tab() { tab_forward(1); }

void Screen::tab_forward(int count) {
    wrap_pending_ = false;
    for (int step = 0; step < count; ++step) {
        cursor_column_ = tab_stops_.next_after(cursor_column_);
    }
}

void Screen::tab_backward(int count) {
    wrap_pending_ = false;
    for (int step = 0; step < count; ++step) {
        cursor_column_ = tab_stops_.previous_before(cursor_column_);
    }
}

void Screen::set_tab_stop() { tab_stops_.set(cursor_column_); }

void Screen::clear_tab_stops(int mode) {
    if (mode == 0) {
        tab_stops_.clear(cursor_column_);
    } else if (mode == 3) {
        tab_stops_.clear_all();
    }
}

}  // namespace witty
