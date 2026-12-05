// MODULE: app/application_mouse
// RESPONSIBILITY: Application handling of mouse and wheel: tab clicks, selection, Ctrl+click links
//                 mouse reporting to programs that asked for it (?1000/?1002/?1003/?1006) and the right-click menu.
// DEPENDS ON: app/application.h, app/mouse_report.h, app/link_opener.h
// EXPOSES: see application.h (on_mouse, on_wheel)
#include <algorithm>
#include <cstdlib>

#include "app/application.h"
#include "app/link_opener.h"
#include "app/mouse_report.h"
#include "clock/monotonic_clock.h"
#include "find/url_finder.h"
#include "layout/tab_bar_geometry.h"

namespace witty {

bool Application::program_wants_mouse(const Pane& pane) const {
    bool tracking = pane.session.screen().modes().mouse_tracking != MouseTracking::Off;
    return tracking && !window_->is_shift_down();  // Shift always gives the mouse back to the terminal
}

void Application::send_mouse_report(const PlacedPane& placed, MouseButton button,
                                    MouseAction action, int x, int y) {
    const Screen& screen = placed.pane->session.screen();
    MouseReport report;
    report.button = button;
    report.action = action;
    int column = static_cast<int>((x - placed.rect.x) / renderer_->cell_width());
    int row = static_cast<int>((y - placed.rect.y) / renderer_->cell_height());
    report.column = std::clamp(column, 0, screen.columns() - 1);
    report.row = std::clamp(row, 0, screen.rows() - 1);
    if (action == MouseAction::Move && report.column == last_report_column_ &&
        report.row == last_report_row_) {
        return;  // programs only want to hear about a new cell
    }
    last_report_column_ = report.column;
    last_report_row_ = report.row;
    report.shift = window_->is_shift_down();
    report.ctrl = window_->is_control_down();
    report.alt = window_->is_alt_down();
    std::string bytes = encode_mouse_report(report, screen.modes().mouse_tracking,
                                            screen.modes().mouse_sgr);
    if (!bytes.empty()) {
        placed.pane->session.send_input(bytes);
    }
}

void Application::on_mouse(const MouseEvent& event) {
    if (wake_screensaver()) {
        return;
    }
    last_mouse_x_ = event.x;
    last_mouse_y_ = event.y;
    bool left_press = event.action == MouseAction::Press && event.button == MouseButton::Left;
    if (drag_tab_index_ >= 0) {
        int target = tab_index_at(event.x, renderer_->cell_width(), workspace_->tab_count());
        if (event.action == MouseAction::Release) {
            drag_tab_index_ = -1;
        } else if (target >= 0 && target != drag_tab_index_) {
            workspace_->move_tab(drag_tab_index_, target);
            drag_tab_index_ = target;
            window_->invalidate();
        }
        return;
    }
    if (workspace_->dragging_divider()) {
        if (event.action == MouseAction::Move) {
            workspace_->drag_divider_to(event.x, event.y);
        } else if (event.action == MouseAction::Release) {
            workspace_->drag_divider_to(event.x, event.y);
            workspace_->end_divider_drag();
        }
        window_->invalidate();
        return;
    }
    if (left_press && event.y >= tab_bar_height() && workspace_->begin_divider_drag(event.x, event.y)) {
        return;
    }
    if (event.action == MouseAction::Press) {
        drag_pane_id_ = 0;
        if (event.y < tab_bar_height()) {
            if (left_press) {
                on_tab_bar_press(event);
            }
            return;
        }
        Pane* pressed = workspace_->focus_pane_at(event.x, event.y);
        if (pressed == nullptr) {
            return;
        }
        drag_pane_id_ = pressed->id;
        click_count_ = left_press ? click_counter_.register_click(monotonic_milliseconds(), event.x, event.y) : 1;
        drag_reported_ = program_wants_mouse(*pressed);
        last_report_column_ = -1;
        last_report_row_ = -1;
        if (left_press && window_->is_control_down() && (!drag_reported_ || window_->is_shift_down())) {
            open_link_at(event);
            drag_pane_id_ = 0;
            window_->invalidate();
            return;  // Ctrl+click opens a link; it does not start a selection
        }
    }
    Pane* focused = workspace_->focused_pane();
    if (focused == nullptr) {
        return;
    }
    int target_pane_id = drag_pane_id_ != 0 ? drag_pane_id_ : focused->id;
    bool reported = drag_pane_id_ != 0 ? drag_reported_ : program_wants_mouse(*focused);
    for (const PlacedPane& placed : workspace_->placed_panes()) {
        if (placed.pane->id != target_pane_id) {
            continue;
        }
        if (reported) {
            send_mouse_report(placed, event.button, event.action, event.x, event.y);
        } else if (event.button == MouseButton::Left && drag_pane_id_ != 0) {
            MouseEvent local = event;
            local.click_count = click_count_;
            local.rectangular = window_->is_alt_down();
            local.x = event.x - placed.rect.x;
            local.y = event.y - placed.rect.y;
            placed.pane->interaction.on_mouse(placed.pane->session.screen(), local,
                                              renderer_->cell_width(), renderer_->cell_height());
        }
    }
    if (event.button == MouseButton::Right && event.action == MouseAction::Release && drag_pane_id_ != 0 && !reported) {
        drag_pane_id_ = 0;
        show_context_menu(event);  // a right click the program did not ask for opens the menu
        window_->invalidate();
        return;
    }
    if (event.action == MouseAction::Release) {
        drag_pane_id_ = 0;
    }
    if (drag_pane_id_ != 0 || event.action != MouseAction::Move) {
        window_->invalidate();
    }
}

void Application::on_tab_bar_press(const MouseEvent& event) {
    int index = tab_index_at(event.x, renderer_->cell_width(), workspace_->tab_count());
    if (index < 0) {
        return;
    }
    renaming_tab_ = false;
    if (tab_close_hit(event.x, renderer_->cell_width(), index)) {
        workspace_->close_tab(index);
        if (workspace_->empty()) {
            window_->post_close();
        }
    } else {
        workspace_->select_tab(index);
        drag_tab_index_ = index;
    }
    window_->invalidate();
}

void Application::open_link_at(const MouseEvent& event) {
    for (const PlacedPane& placed : workspace_->placed_panes()) {
        if (!placed.focused) {
            continue;
        }
        const Screen& screen = placed.pane->session.screen();
        int column = static_cast<int>((event.x - placed.rect.x) / renderer_->cell_width());
        int row = static_cast<int>((event.y - placed.rect.y) / renderer_->cell_height());
        int view_offset = placed.pane->interaction.view().view_offset();
        int line = screen.scrollback_lines() - view_offset + row;
        std::uint32_t link = screen.line_cell(line, column).hyperlink;
        if (link != 0) {
            open_link(screen.hyperlinks().uri(link));
            continue;
        }
        std::optional<UrlAtPoint> url = url_at(screen, LinePoint{line, column});
        if (url.has_value()) {
            open_link(url->url);
        }
    }
}

void Application::on_wheel(int notches) {
    if (wake_screensaver()) {
        return;
    }
    Pane* pane = workspace_->focused_pane();
    if (pane == nullptr) {
        return;
    }
    if (program_wants_mouse(*pane)) {
        MouseButton button = notches > 0 ? MouseButton::WheelUp : MouseButton::WheelDown;
        for (const PlacedPane& placed : workspace_->placed_panes()) {
            if (placed.pane != pane) {
                continue;
            }
            for (int count = 0; count < std::abs(notches); ++count) {
                last_report_column_ = -1;
                send_mouse_report(placed, button, MouseAction::Press, last_mouse_x_, last_mouse_y_);
            }
        }
        return;
    }
    pane->interaction.on_wheel(pane->session.screen(), notches);
    window_->invalidate();
}

}  // namespace witty
