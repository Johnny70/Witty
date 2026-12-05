// MODULE: vt/tab_stops
// RESPONSIBILITY: The horizontal tab stop columns of one screen.
// DEPENDS ON: standard library
// EXPOSES: TabStops
#pragma once

#include <vector>

namespace witty {

// Columns are 0-based. By default there is a stop every 8 columns (8, 16, ...).
class TabStops {
public:
    explicit TabStops(int columns);

    // Keeps the stops of existing columns; new columns get the default stops.
    void resize(int columns);
    void reset_to_defaults();
    void set(int column);
    void clear(int column);
    void clear_all();
    // First stop right of `column`, or the last column when there is none.
    int next_after(int column) const;
    // First stop left of `column`, or column 0 when there is none.
    int previous_before(int column) const;

private:
    bool in_range(int column) const;

    std::vector<bool> stops_;
};

}  // namespace witty
