// MODULE: window/context_menu
// RESPONSIBILITY: The right-click menu: its entries (pure data) and showing it as a Win32 popup menu.
// DEPENDS ON: window/window_events.h, Win32, log/log.h
// EXPOSES: ContextMenuEntry, context_menu_entries, choose_context_menu_command
#pragma once

#include <windows.h>

#include <optional>
#include <string>
#include <vector>

#include "window/window_events.h"

namespace witty {

// One row of the menu. A separator has no command and an empty label.
struct ContextMenuEntry {
    std::wstring label;  // text with the shortcut after a tab
    bool is_separator;
    Command command;     // ignored for a separator
};

// The entries in the order they are shown.
std::vector<ContextMenuEntry> context_menu_entries();

// Shows the menu at the screen position and waits for the choice. nullopt when the user dismissed the
// menu or it could not be created (logged).
std::optional<Command> choose_context_menu_command(HWND owner, int screen_x, int screen_y);

}  // namespace witty
