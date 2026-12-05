// MODULE: vt/scrollback
// RESPONSIBILITY: Bounded history of lines that scrolled off the top of the screen.
// DEPENDS ON: vt/cell.h
// EXPOSES: Scrollback, kDefaultMaxScrollbackLines
#pragma once

#include <cstdint>
#include <deque>
#include <vector>

#include "vt/cell.h"

namespace witty {

constexpr int kDefaultMaxScrollbackLines = 10000;

// Line 0 is the oldest line. When the limit is exceeded the oldest line is dropped and
// every remaining line index decreases by one.
class Scrollback {
public:
    explicit Scrollback(int max_lines);

    int size() const;
    void push_line(std::vector<Cell> line);
    // Returns a blank cell when line or column is outside the stored history.
    Cell cell_at(int line, int column) const;
    void clear();
    // The stored line (may be shorter or longer than the current screen width). `line` must be valid.
    const std::vector<Cell>& line(int line) const;
    // Drops every stored line and stores `lines` instead. The old lines count as trimmed and the
    // new ones as pushed, so observers can tell the history was rebuilt.
    void replace_lines(std::vector<std::vector<Cell>> lines);

    // Monotonic counters: let observers keep a view stable while lines are added or dropped.
    std::int64_t pushed_total() const;
    std::int64_t trimmed_total() const;

private:
    int max_lines_;
    std::deque<std::vector<Cell>> lines_;
    std::int64_t pushed_total_ = 0;
    std::int64_t trimmed_total_ = 0;
};

}  // namespace witty
