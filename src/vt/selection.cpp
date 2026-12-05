// MODULE: vt/selection
// RESPONSIBILITY: Implementation of Selection.
// DEPENDS ON: vt/selection.h
// EXPOSES: see selection.h
#include "vt/selection.h"

#include <algorithm>

namespace witty {

void Selection::start(LinePoint point, bool rectangular) {
    started_ = true;
    rectangular_ = rectangular;
    forced_active_ = false;
    anchor_ = point;
    head_ = point;
}

void Selection::select_range(LinePoint first, LinePoint last) {
    started_ = true;
    rectangular_ = false;
    forced_active_ = true;
    anchor_ = first;
    head_ = last;
}

void Selection::extend(LinePoint point) {
    if (started_) {
        head_ = point;
    }
}

void Selection::clear() {
    started_ = false;
    forced_active_ = false;
}

bool Selection::active() const { return started_ && (forced_active_ || anchor_ != head_); }

bool Selection::rectangular() const { return rectangular_; }

LinePoint Selection::first() const { return std::min(anchor_, head_); }

LinePoint Selection::last() const { return std::max(anchor_, head_); }

LinePoint Selection::top_left() const {
    return LinePoint{std::min(anchor_.line, head_.line), std::min(anchor_.column, head_.column)};
}

LinePoint Selection::bottom_right() const {
    return LinePoint{std::max(anchor_.line, head_.line), std::max(anchor_.column, head_.column)};
}

bool Selection::contains(int line, int column) const {
    if (!active()) {
        return false;
    }
    if (rectangular_) {
        LinePoint top_left_corner = top_left();
        LinePoint bottom_right_corner = bottom_right();
        return line >= top_left_corner.line && line <= bottom_right_corner.line &&
               column >= top_left_corner.column && column <= bottom_right_corner.column;
    }
    LinePoint point{line, column};
    return first() <= point && point <= last();
}

void Selection::shift_lines(int delta) {
    if (!started_) {
        return;
    }
    anchor_.line += delta;
    head_.line += delta;
    if (anchor_.line < 0 || head_.line < 0) {
        clear();
    }
}

}  // namespace witty
