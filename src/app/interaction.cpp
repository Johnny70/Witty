// MODULE: app/interaction
// RESPONSIBILITY: Implementation of Interaction.
// DEPENDS ON: app/interaction.h
// EXPOSES: see interaction.h
#include "app/interaction.h"

#include <cmath>

#include "find/word_bounds.h"
#include "vt/selection_text.h"

namespace witty {

namespace {
constexpr int kLinesPerWheelNotch = 3;

LinePoint point_under_mouse(const TerminalView& view, const Screen& screen, const MouseEvent& event,
                            float cell_width, float cell_height) {
    int column = static_cast<int>(std::floor(static_cast<float>(event.x) / cell_width));
    int row = static_cast<int>(std::floor(static_cast<float>(event.y) / cell_height));
    return view.point_at(screen, column, row);
}
}  // namespace

const TerminalView& Interaction::view() const { return view_; }

void Interaction::on_mouse(const Screen& screen, const MouseEvent& event, float cell_width,
                           float cell_height) {
    LinePoint point = point_under_mouse(view_, screen, event, cell_width, cell_height);
    if (event.action == MouseAction::Press) {
        if (event.click_count == 2) {
            TextRange word = word_at(screen, point);
            view_.select_range(word.first, word.last);
        } else if (event.click_count >= 3) {
            TextRange line = logical_line_at(screen, point);
            view_.select_range(line.first, line.last);
        } else {
            view_.begin_selection(point, event.rectangular);
        }
        dragging_ = event.click_count < 2;  // a word or line stays as selected, dragging does not change it
    } else if (event.action == MouseAction::Move && dragging_) {
        view_.extend_selection(point);
    } else if (event.action == MouseAction::Release && dragging_) {
        view_.extend_selection(point);
        dragging_ = false;
    }
}

void Interaction::show_match(const Screen& screen, LinePoint first, LinePoint last) {
    view_.select_range(first, last);
    view_.scroll_to_show_line(screen, first.line);
}

void Interaction::clear_selection() { view_.clear_selection(); }

void Interaction::scroll_top_to_line(const Screen& screen, int line) {
    view_.scroll_top_to_line(screen, line);
}

void Interaction::on_wheel(const Screen& screen, int notches) {
    view_.scroll_by(screen, notches * kLinesPerWheelNotch);
}

void Interaction::on_scroll_command(const Screen& screen, Command command) {
    if (command == Command::ScrollPageUp) {
        view_.scroll_page(screen, 1);
    } else if (command == Command::ScrollPageDown) {
        view_.scroll_page(screen, -1);
    }
}

void Interaction::on_input_sent() {
    view_.scroll_to_bottom();
    view_.clear_selection();
}

void Interaction::on_screen_changed(const Screen& screen) { view_.sync_with_screen(screen); }

std::string Interaction::selected_text(const Screen& screen) const {
    return witty::selected_text(screen, view_.selection());
}

}  // namespace witty
