// MODULE: window/key_binding_commands
// RESPONSIBILITY: The config names of all terminal commands.
// DEPENDS ON: window/window_events.h
// EXPOSES: kCommandNames
#pragma once

#include <array>
#include <string_view>
#include <utility>

#include "window/window_events.h"

namespace witty {

inline constexpr std::array<std::pair<std::string_view, Command>, 29> kCommandNames = {{
    {"copy", Command::Copy},
    {"paste", Command::Paste},
    {"copy_or_interrupt", Command::CopyOrInterrupt},
    {"scroll_page_up", Command::ScrollPageUp},
    {"scroll_page_down", Command::ScrollPageDown},
    {"new_tab", Command::NewTab},
    {"close_pane", Command::ClosePane},
    {"split_right", Command::SplitRight},
    {"split_down", Command::SplitDown},
    {"next_tab", Command::NextTab},
    {"previous_tab", Command::PreviousTab},
    {"next_pane", Command::NextPane},
    {"previous_pane", Command::PreviousPane},
    {"pane_wider", Command::PaneWider},
    {"pane_narrower", Command::PaneNarrower},
    {"pane_taller", Command::PaneTaller},
    {"pane_shorter", Command::PaneShorter},
    {"zoom_pane", Command::ZoomPane},
    {"swap_pane_with_previous", Command::SwapPaneWithPrevious},
    {"swap_pane_with_next", Command::SwapPaneWithNext},
    {"rename_tab", Command::RenameTab},
    {"move_pane_to_new_tab", Command::MovePaneToNewTab},
    {"new_window", Command::NewWindow},
    {"search", Command::Search},
    {"previous_prompt", Command::PreviousPrompt},
    {"next_prompt", Command::NextPrompt},
    {"next_layout", Command::NextLayout},
    {"open_settings", Command::OpenSettings},
    {"show_welcome", Command::ShowWelcome},
}};

}  // namespace witty
