// MODULE: app/terminal_view
// RESPONSIBILITY: What part of the history is visible, and the current selection.
// DEPENDS ON: vt/screen.h, vt/selection.h
// EXPOSES: TerminalView
#pragma once

#include <cstdint>

#include "vt/screen.h"
#include "vt/selection.h"

namespace witty {

// `view_offset` is the number of lines the view is scrolled back from the bottom (0 = live).
class TerminalView {
public:
    int view_offset() const;
    const Selection& selection() const;

    // Positive `lines` scroll towards older output. Always clamped to the history.
    void scroll_by(const Screen& screen, int lines);
    void scroll_page(const Screen& screen, int direction);  // +1 older, -1 newer
    void scroll_to_bottom();

    // Call after the screen changed (output arrived, resize). Keeps the view and the
    // selection on the same content while lines are added to or dropped from the history.
    // After a reflow the view goes to the bottom and the selection is cleared.
    void sync_with_screen(const Screen& screen);

    // Absolute line coordinates of a visible cell.
    LinePoint point_at(const Screen& screen, int column, int row) const;
    void begin_selection(LinePoint point, bool rectangular = false);
    void select_range(LinePoint first, LinePoint last);
    // Scrolls so that `line` is the top visible line (clamped to the history).
    void scroll_top_to_line(const Screen& screen, int line);
    // Scrolls only when `line` is not visible; then it is shown in the middle.
    void scroll_to_show_line(const Screen& screen, int line);
    void extend_selection(LinePoint point);
    void clear_selection();

private:
    int offset_ = 0;
    Selection selection_;
    std::int64_t seen_pushed_total_ = 0;
    std::int64_t seen_trimmed_total_ = 0;
    std::int64_t seen_reflow_count_ = 0;
};

}  // namespace witty
