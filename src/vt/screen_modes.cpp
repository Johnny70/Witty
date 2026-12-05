// MODULE: vt/screen_modes
// RESPONSIBILITY: Setting the TerminalModes of a Screen and origin-relative cursor positioning.
// DEPENDS ON: vt/screen.h
// EXPOSES: see screen.h (modes section)
#include <algorithm>

#include "vt/screen.h"

namespace witty {

const TerminalModes& Screen::modes() const { return modes_; }
int Screen::scroll_top() const { return scroll_top_; }

void Screen::set_autowrap(bool enabled) {
    modes_.autowrap = enabled;
    if (!enabled) {
        wrap_pending_ = false;
    }
}

void Screen::set_origin_mode(bool enabled) {
    modes_.origin = enabled;
    move_cursor_to_origin_relative(0, 0);
}

void Screen::set_cursor_blink(bool enabled) { modes_.cursor_blink = enabled; }
void Screen::set_focus_reporting(bool enabled) { modes_.focus_reporting = enabled; }
void Screen::set_mouse_tracking(MouseTracking level, bool enabled) {
    if (enabled) {
        modes_.mouse_tracking = level;
    } else if (modes_.mouse_tracking == level) {
        modes_.mouse_tracking = MouseTracking::Off;
    }
}

void Screen::set_mouse_sgr(bool enabled) { modes_.mouse_sgr = enabled; }
void Screen::set_synchronized_output(bool enabled) { modes_.synchronized_output = enabled; }

void Screen::set_application_keypad(bool enabled) { modes_.application_keypad = enabled; }
void Screen::set_cursor_shape(CursorShape shape) { modes_.cursor_shape = shape; }

void Screen::set_default_cursor(CursorShape shape, bool blink) {
    default_cursor_shape_ = shape;
    default_cursor_blink_ = blink;
    use_default_cursor();
}

void Screen::use_default_cursor() {
    modes_.cursor_shape = default_cursor_shape_;
    modes_.cursor_blink = default_cursor_blink_;
}

void Screen::move_cursor_to_origin_relative(int row, int column) {
    if (!modes_.origin) {
        move_cursor_to(row, column);
        return;
    }
    int absolute_row = std::clamp(scroll_top_ + row, scroll_top_, scroll_bottom_);
    move_cursor_to(absolute_row, column);
}

}  // namespace witty
