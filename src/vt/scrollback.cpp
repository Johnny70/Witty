// MODULE: vt/scrollback
// RESPONSIBILITY: Implementation of the scrollback history.
// DEPENDS ON: vt/scrollback.h
// EXPOSES: see scrollback.h
#include "vt/scrollback.h"

#include <stdexcept>
#include <utility>

namespace witty {

Scrollback::Scrollback(int max_lines) : max_lines_(max_lines) {
    if (max_lines <= 0) {
        throw std::invalid_argument("Scrollback limit must be positive");
    }
}

int Scrollback::size() const { return static_cast<int>(lines_.size()); }

void Scrollback::push_line(std::vector<Cell> line) {
    lines_.push_back(std::move(line));
    ++pushed_total_;
    if (size() > max_lines_) {
        lines_.pop_front();
        ++trimmed_total_;
    }
}

Cell Scrollback::cell_at(int line, int column) const {
    if (line < 0 || line >= size() || column < 0) {
        return Cell{};
    }
    const std::vector<Cell>& stored = lines_[static_cast<size_t>(line)];
    if (static_cast<size_t>(column) >= stored.size()) {
        return Cell{};
    }
    return stored[static_cast<size_t>(column)];
}

void Scrollback::clear() {
    trimmed_total_ += size();
    lines_.clear();
}

const std::vector<Cell>& Scrollback::line(int line) const {
    return lines_.at(static_cast<size_t>(line));
}

void Scrollback::replace_lines(std::vector<std::vector<Cell>> lines) {
    clear();
    for (std::vector<Cell>& stored : lines) {
        push_line(std::move(stored));
    }
}

std::int64_t Scrollback::pushed_total() const { return pushed_total_; }
std::int64_t Scrollback::trimmed_total() const { return trimmed_total_; }

}  // namespace witty
