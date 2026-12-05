// MODULE: vt/selection
// RESPONSIBILITY: A stream selection between two points in absolute line coordinates.
// DEPENDS ON: standard library
// EXPOSES: LinePoint, Selection
#pragma once

#include <compare>

namespace witty {

// `line` counts from the oldest scrollback line (0) through the screen rows.
struct LinePoint {
    int line = 0;
    int column = 0;

    friend auto operator<=>(const LinePoint&, const LinePoint&) = default;
};

// A selection is active only when anchor and head differ (a plain click selects nothing).
// Both end points are included.
class Selection {
public:
    // A rectangular selection covers the block between the two corners instead of a stream of text.
    void start(LinePoint point, bool rectangular = false);
    // Selects `first` through `last` at once; active even when they are the same cell.
    void select_range(LinePoint first, LinePoint last);
    void extend(LinePoint point);
    void clear();
    bool active() const;
    bool contains(int line, int column) const;
    bool rectangular() const;
    LinePoint first() const;  // earlier end point; requires active()
    LinePoint last() const;   // later end point; requires active()
    // The corners of a rectangular selection; require active().
    LinePoint top_left() const;
    LinePoint bottom_right() const;
    // Moves both end points by `delta` lines; clears the selection if one leaves the history.
    void shift_lines(int delta);

private:
    bool started_ = false;
    bool rectangular_ = false;
    bool forced_active_ = false;
    LinePoint anchor_;
    LinePoint head_;
};

}  // namespace witty
