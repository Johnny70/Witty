// MODULE: app/application_welcome
// RESPONSIBILITY: Application::open_first_tab, the first tab with or without the welcome screen.
// DEPENDS ON: app/application.h, welcome/welcome_policy.h, log/log.h
// EXPOSES: see application.h
#include "app/application.h"

#include <filesystem>

#include "log/log.h"
#include "welcome/welcome_policy.h"

namespace witty {

bool Application::open_first_tab(std::string& error) {
    std::filesystem::path marker_path = welcome_marker_path();
    bool marker_exists = config_.startup_screen == StartupScreen::FirstTime && welcome_marker_exists(marker_path);
    // Without a welcome command (Linux, or cmd.exe missing and already logged) the first tab is a plain one.
    if (workspace_->has_welcome_command() && should_show_welcome(config_.startup_screen, marker_exists)) {
        if (workspace_->open_welcome_tab(error, start_directory_)) {
            write_welcome_marker(marker_path);  // a failure is logged; the welcome screen may then show again
            return true;
        }
        log_error("application", "welcome screen failed, opening a plain tab: " + error);
    }
    return workspace_->open_tab(error, start_directory_);
}

}  // namespace witty
