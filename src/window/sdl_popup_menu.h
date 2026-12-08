// MODULE: window/sdl_popup_menu
// RESPONSIBILITY: The right-click menu on Linux: its entries (pure data) and a small borderless SDL window that shows them and waits for the choice.
// DEPENDS ON: window/window_events.h, settings_ui/panel_canvas.h, render/freetype_font.h, SDL2
// EXPOSES: PopupMenuEntry, popup_menu_entries, choose_popup_command
#pragma once

#include <SDL.h>

#include <optional>
#include <string>
#include <vector>

#include "window/window_events.h"

namespace witty {

// One row of the menu. A separator has no command and empty texts.
struct PopupMenuEntry {
    std::string label;
    std::string shortcut;
    bool is_separator;
    Command command;  // ignored for a separator
};

// The same entries and order as the Windows menu.
std::vector<PopupMenuEntry> popup_menu_entries();

// Shows the menu with its top left corner at the mouse pointer and waits (`client_x`, `client_y` of `owner` are used only when the pointer position is unknown). nullopt when the
// user dismissed it (Escape, a click outside, focus lost) or it could not be created (logged).
std::optional<Command> choose_popup_command(SDL_Window* owner, int client_x, int client_y);

}  // namespace witty
