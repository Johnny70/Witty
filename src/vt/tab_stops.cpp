// MODULE: vt/tab_stops
// RESPONSIBILITY: Implementation of TabStops.
// DEPENDS ON: vt/tab_stops.h
// EXPOSES: see tab_stops.h
#include "vt/tab_stops.h"

#include <algorithm>

namespace witty {

namespace {

constexpr int kDefaultTabWidth = 8;

}  // namespace

TabStops::TabStops(int columns) { resize(columns); }

void TabStops::resize(int columns) {
    int old_size = static_cast<int>(stops_.size());
    int new_size = std::max(columns, 0);
    stops_.resize(static_cast<size_t>(new_size), false);
    for (int column = old_size; column < new_size; ++column) {
        stops_[static_cast<size_t>(column)] = column > 0 && column % kDefaultTabWidth == 0;
    }
}

void TabStops::reset_to_defaults() {
    int size = static_cast<int>(stops_.size());
    stops_.clear();
    resize(size);
}

bool TabStops::in_range(int column) const {
    return column >= 0 && column < static_cast<int>(stops_.size());
}

void TabStops::set(int column) {
    if (in_range(column)) {
        stops_[static_cast<size_t>(column)] = true;
    }
}

void TabStops::clear(int column) {
    if (in_range(column)) {
        stops_[static_cast<size_t>(column)] = false;
    }
}

void TabStops::clear_all() { std::fill(stops_.begin(), stops_.end(), false); }

int TabStops::next_after(int column) const {
    int last = static_cast<int>(stops_.size()) - 1;
    for (int candidate = std::max(column + 1, 0); candidate <= last; ++candidate) {
        if (stops_[static_cast<size_t>(candidate)]) {
            return candidate;
        }
    }
    return std::max(last, 0);
}

int TabStops::previous_before(int column) const {
    int start = std::min(column - 1, static_cast<int>(stops_.size()) - 1);
    for (int candidate = start; candidate > 0; --candidate) {
        if (stops_[static_cast<size_t>(candidate)]) {
            return candidate;
        }
    }
    return 0;
}

}  // namespace witty
