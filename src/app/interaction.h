// MODULE: app/interaction
// RESPONSIBILITY: Turn mouse, wheel and scroll commands into view and selection changes (click,
//                 double click = word, triple click = line, Alt = rectangle).
// DEPENDS ON: app/terminal_view.h, vt/screen.h, vt/selection_text.h, window/window_events.h
// EXPOSES: Interaction
#pragma once

#include <string>

#include "app/terminal_view.h"
#include "vt/screen.h"
#include "window/window_events.h"

namespace witty {

class Interaction {
public:
    const TerminalView& view() const;

    // Left button drag selects text. `cell_width` and `cell_height` are in pixels.
    void on_mouse(const Screen& screen, const MouseEvent& event, float cell_width,
                  float cell_height);
    // Selects a search hit and scrolls to it when it is out of view.
    void show_match(const Screen& screen, LinePoint first, LinePoint last);
    void clear_selection();
    void scroll_top_to_line(const Screen& screen, int line);
    // Positive notches scroll towards older output.
    void on_wheel(const Screen& screen, int notches);
    // Only ScrollPageUp and ScrollPageDown are handled here; other commands are ignored.
    void on_scroll_command(const Screen& screen, Command command);

    // The user typed or pasted: jump to the live screen and drop the selection.
    void on_input_sent();
    // The screen changed (output or resize).
    void on_screen_changed(const Screen& screen);

    // Selected text as UTF-8, empty when nothing is selected.
    std::string selected_text(const Screen& screen) const;

private:
    TerminalView view_;
    bool dragging_ = false;
};

}  // namespace witty
