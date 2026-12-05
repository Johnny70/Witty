// MODULE: vt/screen_alternate
// RESPONSIBILITY: Switching a Screen between its primary grid and the alternate screen.
// DEPENDS ON: vt/screen.h
// EXPOSES: see screen.h (alternate screen section)
#include <utility>

#include "vt/screen.h"

namespace witty {

void Screen::enter_alternate_screen() {
    if (alternate_active_) {
        return;
    }
    normalize_rows();
    saved_primary_cells_ = std::move(cells_);
    cells_.assign(static_cast<size_t>(columns_) * static_cast<size_t>(rows_), Cell{});
    saved_primary_graphics_ = std::move(graphics_);
    graphics_ = GraphicsState{};
    alternate_active_ = true;
    alternate_keyboard_flags_.clear();
    wrap_pending_ = false;
    scroll_top_ = 0;
    scroll_bottom_ = rows_ - 1;
}

void Screen::leave_alternate_screen() {
    if (!alternate_active_) {
        return;
    }
    cells_ = std::move(saved_primary_cells_);
    saved_primary_cells_.clear();
    first_row_ = 0;  // the saved grid was normalized when it was put away
    graphics_ = std::move(saved_primary_graphics_);
    saved_primary_graphics_ = GraphicsState{};
    alternate_active_ = false;
    alternate_keyboard_flags_.clear();
    wrap_pending_ = false;
    scroll_top_ = 0;
    scroll_bottom_ = rows_ - 1;
}

}  // namespace witty
