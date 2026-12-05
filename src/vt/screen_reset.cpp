// MODULE: vt/screen_reset
// RESPONSIBILITY: Full terminal reset (RIS) of a Screen.
// DEPENDS ON: vt/screen.h
// EXPOSES: see screen.h (reset)
#include "vt/screen.h"

namespace witty {

void Screen::reset() {
    leave_alternate_screen();
    cells_.assign(static_cast<size_t>(columns_) * static_cast<size_t>(rows_), Cell{});
    first_row_ = 0;
    graphics_ = GraphicsState{};
    cursor_column_ = 0;
    cursor_row_ = 0;
    wrap_pending_ = false;
    cursor_visible_ = true;
    bracketed_paste_ = false;
    application_cursor_keys_ = false;
    modes_ = TerminalModes{};
    use_default_cursor();
    scroll_top_ = 0;
    scroll_bottom_ = rows_ - 1;
    style_ = Style{};
    saved_cursor_ = SavedCursor{};
    last_codepoint_ = 0;
    current_hyperlink_ = 0;
    tab_stops_.reset_to_defaults();
}

}  // namespace witty
