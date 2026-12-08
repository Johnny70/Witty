// MODULE: app/application_input
// RESPONSIBILITY: Application handling of keyboard commands and clipboard.
// DEPENDS ON: app/application.h
// EXPOSES: see application.h (on_input, on_command, copy and paste)
#include "app/application.h"

#include "app/new_window.h"
#include "find/text_search.h"
#include "app/paste_confirmation.h"
#include "app/paste_text.h"
#include "text/text_encoding.h"
#include "clipboard/clipboard.h"
#include "log/log.h"

namespace witty {

namespace {
constexpr float kResizeStep = 0.05f;  // share of the split per key press
constexpr size_t kMaxTabTitleBytes = 60;
}  // namespace

void Application::on_input(const std::string& bytes) {
    if (wake_screensaver()) {
        return;
    }
    Pane* pane = workspace_->focused_pane();
    if (pane == nullptr) {
        return;
    }
    if (renaming_tab_) {
        on_rename_input(bytes);
        return;
    }
    if (search_.active()) {
        on_search_input(bytes);
        return;
    }
    pane->interaction.on_input_sent();
    pane->session.send_input(bytes);
    window_->invalidate();
}

void Application::on_rename_input(const std::string& bytes) {
    if (bytes == "\r") {
        workspace_->set_tab_title(workspace_->active_tab(), rename_buffer_);
        renaming_tab_ = false;
    } else if (bytes == "\x1b") {
        renaming_tab_ = false;
    } else if (bytes == "\x7f" || bytes == "\x08") {
        while (!rename_buffer_.empty() &&
               (static_cast<unsigned char>(rename_buffer_.back()) & 0xC0) == 0x80) {
            rename_buffer_.pop_back();  // UTF-8 continuation bytes
        }
        if (!rename_buffer_.empty()) {
            rename_buffer_.pop_back();
        }
    } else if (!bytes.empty() && static_cast<unsigned char>(bytes[0]) >= 0x20 && bytes[0] != 0x7f &&
               rename_buffer_.size() + bytes.size() <= kMaxTabTitleBytes) {
        rename_buffer_ += bytes;
    }
    window_->invalidate();
}

void Application::on_search_input(const std::string& bytes) {
    SearchAction action = search_.on_input(bytes);
    if (action == SearchAction::Close) {
        search_.end();
    } else if (action != SearchAction::None) {
        run_search(action);
    }
    window_->invalidate();
}

void Application::run_search(SearchAction action) {
    Pane* pane = workspace_->focused_pane();
    const Screen& screen = pane->session.screen();
    int total_lines = screen.scrollback_lines() + screen.rows();
    LinePoint end_of_buffer{total_lines - 1, screen.columns() - 1};
    LinePoint start_of_buffer{0, 0};
    const std::optional<TextMatch>& current = search_.match();
    std::u32string query = search_.query_codepoints();
    std::optional<TextMatch> found;
    if (action == SearchAction::QueryChanged) {
        found = find_text(screen, query, current ? current->first : end_of_buffer,
                          SearchDirection::Older, true);
    } else if (action == SearchAction::FindOlder) {
        found = find_text(screen, query, current ? current->first : end_of_buffer,
                          SearchDirection::Older, !current.has_value());
    } else if (action == SearchAction::FindNewer) {
        found = find_text(screen, query, current ? current->first : start_of_buffer,
                          SearchDirection::Newer, !current.has_value());
    }
    search_.set_match(found);
    if (found.has_value()) {
        pane->interaction.show_match(screen, found->first, found->last);
    } else {
        pane->interaction.clear_selection();
    }
}

void Application::jump_to_prompt(int direction) {
    Pane* pane = workspace_->focused_pane();
    const Screen& screen = pane->session.screen();
    int top_visible = screen.scrollback_lines() - pane->interaction.view().view_offset();
    std::vector<int> prompts = screen.prompt_lines();
    if (direction < 0) {
        for (size_t index = prompts.size(); index-- > 0;) {
            if (prompts[index] < top_visible) {
                pane->interaction.scroll_top_to_line(screen, prompts[index]);
                return;
            }
        }
        return;
    }
    for (int line : prompts) {
        if (line > top_visible) {
            pane->interaction.scroll_top_to_line(screen, line);
            return;
        }
    }
    pane->interaction.scroll_top_to_line(screen, screen.scrollback_lines());  // live screen
}

void Application::split(SplitDirection direction) {
    std::string error;
    if (!workspace_->split_focused(direction, error)) {
        log_error("application", "split failed: " + error);
    }
}

void Application::on_command(Command command) {
    if (wake_screensaver()) {
        return;
    }
    Pane* pane = workspace_->focused_pane();
    if (pane == nullptr) {
        return;
    }
    std::string error;
    switch (command) {
        case Command::Copy: copy_selection(); return;
        case Command::Paste: paste_clipboard(); return;
        case Command::CopyOrInterrupt:
            if (!pane->interaction.selected_text(pane->session.screen()).empty()) {
                copy_selection();
            } else {
                pane->session.send_input("\x03");
            }
            return;
        case Command::ScrollPageUp:
        case Command::ScrollPageDown:
            pane->interaction.on_scroll_command(pane->session.screen(), command);
            break;
        case Command::NewTab:
            if (!workspace_->open_tab(error)) {
                log_error("application", "new tab failed: " + error);
            }
            break;
        case Command::ClosePane:
            workspace_->close_focused_pane();
            break;
        case Command::SplitRight: split(SplitDirection::Right); break;
        case Command::SplitDown: split(SplitDirection::Down); break;
        case Command::NextTab: workspace_->select_tab_relative(1); break;
        case Command::PreviousTab: workspace_->select_tab_relative(-1); break;
        case Command::NextPane: workspace_->focus_pane_relative(1); break;
        case Command::PreviousPane: workspace_->focus_pane_relative(-1); break;
        case Command::PaneWider: workspace_->resize_focused(SplitDirection::Right, kResizeStep); break;
        case Command::PaneNarrower: workspace_->resize_focused(SplitDirection::Right, -kResizeStep); break;
        case Command::PaneTaller: workspace_->resize_focused(SplitDirection::Down, kResizeStep); break;
        case Command::PaneShorter: workspace_->resize_focused(SplitDirection::Down, -kResizeStep); break;
        case Command::NextLayout: workspace_->cycle_layout(); break;
        case Command::OpenSettings: launch_settings_window(); break;
        case Command::ShowWelcome:
            if (!workspace_->open_welcome_tab(error)) {
                log_error("application", "welcome tab failed: " + error);
            }
            break;
        case Command::ZoomPane: workspace_->toggle_zoom(); break;
        case Command::SwapPaneWithPrevious: workspace_->swap_focused(-1); break;
        case Command::SwapPaneWithNext: workspace_->swap_focused(1); break;
        case Command::RenameTab:
            renaming_tab_ = true;
            rename_buffer_ = workspace_->tab_title(workspace_->active_tab());
            break;
        case Command::MovePaneToNewTab: workspace_->move_focused_pane_to_new_tab(); break;
        case Command::NewWindow: launch_new_window(); break;
        case Command::Search:
            renaming_tab_ = false;
            search_.begin();
            break;
        case Command::PreviousPrompt: jump_to_prompt(-1); break;
        case Command::NextPrompt: jump_to_prompt(1); break;
    }
    if (workspace_->empty()) {
        window_->post_close();
        return;
    }
    window_->invalidate();
}

void Application::copy_selection() {
    Pane* pane = workspace_->focused_pane();
    std::string text = pane->interaction.selected_text(pane->session.screen());
    if (text.empty()) {
        return;
    }
    if (!set_clipboard_text(window_->native_handle(), text)) {
        log_error("application", "copy to clipboard failed");
    }
}

void Application::paste_clipboard() {
    Pane* pane = workspace_->focused_pane();
    std::string text;
    if (!get_clipboard_text(window_->native_handle(), text)) {
        return;
    }
    bool bracketed = pane->session.screen().bracketed_paste();
    if (paste_needs_confirmation(text, bracketed, config_.confirm_multiline_paste)) {
        std::string question = "Paste " + std::to_string(paste_line_count(text)) +
                               " lines? The shell may run them straight away.";
        if (!window_->ask_yes_no("Witty", question, DialogIcon::Question)) {
            return;
        }
    }
    std::string bytes = prepare_paste_text(text, bracketed);
    if (!bytes.empty()) {
        on_input(bytes);
    }
}

}  // namespace witty
