// MODULE: settings_ui/settings_window
// RESPONSIBILITY: The settings window itself: window class, message handling and message loop.
// DEPENDS ON: settings_ui/settings_state.h, settings_ui/settings_list.h, settings_ui/settings_editor.h, settings_ui/settings_layout.h
// EXPOSES: SettingsWindow, run_settings_window
#pragma once

#include <windows.h>

#include <string>

#include "settings_ui/settings_state.h"

namespace witty {

class SettingsWindow {
public:
    // The window changes the witty.conf at `config_path` and watches it for changes made elsewhere.
    explicit SettingsWindow(const std::filesystem::path& config_path) : state_(config_path) {}
    ~SettingsWindow();
    SettingsWindow(const SettingsWindow&) = delete;
    SettingsWindow& operator=(const SettingsWindow&) = delete;

    // Creates the window and its controls. Returns false (and logs) when Windows refuses.
    bool create(bool visible);

    // Runs until the window is closed. Returns the exit code.
    int run_message_loop();

    // For tests: the window and everything it remembers.
    SettingsState& state() { return state_; }

private:
    static LRESULT CALLBACK window_procedure(HWND window, UINT message, WPARAM w, LPARAM l);
    LRESULT handle_message(HWND window, UINT message, WPARAM w, LPARAM l);
    void on_command(int control_id, int code);
    void on_list_notification(const NMHDR& header);
    bool handle_key_before_dispatch(const MSG& message);

    SettingsState state_;
};

// Shows the settings window for the user's witty.conf and returns when it is closed.
// This is what `witty.exe --settings` runs.
int run_settings_window();

}  // namespace witty
