// MODULE: app/application
// RESPONSIBILITY: Wire window, renderer, workspace, config and clipboard together.
// DEPENDS ON: window/window.h, render/renderer.h, app/workspace.h, config/config.h,
//             clipboard/clipboard.h, app/paste_text.h, pty/shell_locator.h, remote/remote_server.h
// EXPOSES: Application
// NOTE: implemented in application.cpp (startup, paint, resize, output) and
//       application_input.cpp (keyboard commands, mouse, clipboard).
#pragma once

#include <memory>
#include <string>

#include "app/click_counter.h"
#include "app/idle_tracker.h"
#include "app/tick_rate.h"
#include "app/paint_gate.h"
#include "app/search_state.h"
#include "app/workspace.h"
#include "config/config.h"
#include "config/config_watcher.h"
#include "remote/remote_server.h"
#include "remote/request_mailbox.h"
#include "render/renderer.h"
#include "update/update_worker.h"
#include "window/window.h"

namespace witty {

class Application {
public:
    // Returns the process exit code. Failures are logged and shown to the user.
    int run();

    // Folder the first tab starts in (from --cwd). When set, the saved session is not restored.
    void set_start_directory(std::string start_directory);
    // Command the first tab runs instead of the usual shell (from --exec). When set, the saved
    // session is not restored and the welcome screen is skipped, same as --cwd above.
    void set_start_command_line(std::wstring start_command_line);

private:
    WindowHandlers make_handlers();
    void on_paint();
    void on_client_resized(int width_pixels, int height_pixels);
    void on_dpi_changed(int dpi);
    void on_wake();
    void update_workspace_area(int width_pixels, int height_pixels);
    void show_startup_error(const std::string& message) const;

    void on_input(const std::string& bytes);
    void on_command(Command command);
    void on_mouse(const MouseEvent& event);
    void on_wheel(int notches);
    void on_tick();
    // Records user activity; true when the screensaver was running (the input that woke it is swallowed).
    bool wake_screensaver();
    // Re-reads witty.conf when it was saved and applies the live settings (see config/live_settings.h).
    void reload_config_if_saved();
    void on_focus_changed(bool focused);
    void request_paint();
    bool any_visible_pane_synchronized() const;
    // Writes clipboard text requested by programs (OSC 52) and flashes the taskbar on bell.
    void deliver_host_events();
    void restore_saved_session();
    // The first tab: the welcome screen when the startup_screen setting and the marker file say so, else a plain shell.
    bool open_first_tab(std::string& error);
    void save_session_if_enabled();
    // Without --cwd the first tab starts in the folder the user last stood in (application_last_folder.cpp).
    void use_last_folder_as_start();
    // Saves the folder of the focused pane when it has changed; called on every tick.
    void remember_last_folder();
    // True when the program in `pane` asked for mouse reports and Shift is not held.
    bool program_wants_mouse(const Pane& pane) const;
    void send_mouse_report(const PlacedPane& placed, MouseButton button, MouseAction action, int x,
                           int y);
    // Opens the hyperlink under the mouse in the focused pane, if there is one.
    void open_link_at(const MouseEvent& event);
    void show_context_menu(const MouseEvent& event);
    // Starts the background check for a newer version when check_for_updates is on.
    void start_update_check();
    // Asks before installing an offered version; after an install restarts Witty when the window has closed.
    void handle_update_events();
    void split(SplitDirection direction);
    void copy_selection();
    void paste_clipboard();
    int tab_bar_height() const;
    // A left press in the tab bar: close button, select, or the start of a drag to reorder.
    void on_tab_bar_press(const MouseEvent& event);
    // While renaming a tab, typed bytes edit its name instead of going to the shell.
    void on_rename_input(const std::string& bytes);
    // While searching, typed bytes edit the query instead of going to the shell.
    void on_search_input(const std::string& bytes);
    void run_search(SearchAction action);
    // direction -1 = the previous prompt above the view, +1 = the next one below it (or the live screen).
    void jump_to_prompt(int direction);

    std::unique_ptr<Window> window_ = create_window();
    Config config_;
    std::string start_directory_;
    std::wstring start_command_line_;  // from --exec; empty = none (run the usual first tab instead)
    std::string remembered_folder_;  // the folder last written to the last-folder file
    std::unique_ptr<ConfigWatcher> config_watcher_;  // set in run()
    std::unique_ptr<Renderer> renderer_;
    std::unique_ptr<Workspace> workspace_;
    // Remote control (phase 5): the pipe thread queues requests, on_wake executes them on the UI thread.
    RequestMailbox remote_mailbox_{[this] { window_->post_wake(); }};
    std::unique_ptr<RemoteServer> remote_server_ = create_remote_server();
    UpdateWorker update_worker_{[this] { window_->post_wake(); }};
    bool restart_after_exit_ = false;  // a new version was installed, start it when this window is closed
    PaintGate paint_gate_;
    bool paint_held_ = false;      // output arrived while synchronized output held painting back
    IdleTracker idle_;  // starts the Matrix rain after screensaver_minutes without input
    unsigned tick_milliseconds_ = kIdleTickMilliseconds;  // the rate the window was last told to tick at
    bool cursor_blink_on_ = true;  // current phase for panes with a blinking cursor
    int drag_tab_index_ = -1;  // tab being dragged to a new place, -1 = none
    bool renaming_tab_ = false;
    SearchState search_;
    ClickCounter click_counter_{window_->double_click_milliseconds(), 4};
    std::string rename_buffer_;
    int click_count_ = 1;  // of the latest left press
    int drag_pane_id_ = 0;  // pane that received the mouse press, 0 = none
    bool drag_reported_ = false;  // the press went to the program, so the drag and release do too
    int last_mouse_x_ = 0;        // newest mouse position in client pixels, used for wheel reports
    int last_mouse_y_ = 0;
    int last_report_column_ = -1;  // cell of the last mouse report, motion in one cell is not repeated
    int last_report_row_ = -1;
};

}  // namespace witty
