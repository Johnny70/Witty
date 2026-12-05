// MODULE: app/application_context_menu
// RESPONSIBILITY: Show the right-click menu where the mouse was released and run the chosen command.
// DEPENDS ON: app/application.h, window/window.h
// EXPOSES: see application.h (show_context_menu)
#include <optional>
#include <string>

#include "app/application.h"

namespace witty {

void Application::show_context_menu(const MouseEvent& event) {
    std::optional<Command> chosen = window_->show_context_menu(event.x, event.y);
    if (chosen.has_value()) {
        on_command(*chosen);
    }
}

}  // namespace witty
