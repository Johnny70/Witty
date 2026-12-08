// MODULE: app/application
// RESPONSIBILITY: Application startup, painting, resizing and shell output handling.
// DEPENDS ON: app/application.h
// EXPOSES: see application.h
#include "app/application.h"

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <utility>

#include "app/new_window.h"
#include "app/remote_executor.h"
#include "app/cursor_blink.h"
#include "app/scene_builder.h"
#include "app/welcome_command.h"
#include "app/workspace_area.h"
#include "config/live_settings.h"
#include "app/session_store.h"
#include "clipboard/clipboard.h"
#include "config/config_loader.h"
#include "clock/monotonic_clock.h"
#include "layout/tab_bar_geometry.h"
#include "log/log.h"
#include "paths/user_folders.h"
#include "pty/shell_locator.h"
#include "remote/json_text.h"
#include "text/text_encoding.h"
#include "window/dpi_scale.h"

namespace witty {

WindowHandlers Application::make_handlers() {
    WindowHandlers handlers;
    handlers.on_paint = [this](int, int) { on_paint(); };
    handlers.on_input = [this](const std::string& bytes) { on_input(bytes); };
    handlers.on_command = [this](Command command) { on_command(command); };
    handlers.on_mouse = [this](const MouseEvent& event) { on_mouse(event); };
    handlers.on_wheel = [this](int notches) { on_wheel(notches); };
    handlers.on_client_resized = [this](int width, int height) { on_client_resized(width, height); };
    handlers.on_dpi_changed = [this](int dpi) { on_dpi_changed(dpi); };
    handlers.on_wake = [this] { on_wake(); };
    handlers.on_tick = [this] { on_tick(); };
    handlers.on_focus_changed = [this](bool focused) { on_focus_changed(focused); };
    handlers.keyboard_flags = [this] {
        Pane* pane = workspace_->focused_pane();
        return pane == nullptr ? 0 : pane->session.screen().keyboard_flags().flags();
    };
    handlers.application_cursor_keys = [this] {
        Pane* pane = workspace_->focused_pane();
        return pane != nullptr && pane->session.screen().application_cursor_keys();
    };
    return handlers;
}

int Application::tab_bar_height() const { return tab_bar_height_pixels(renderer_->cell_height()); }

void Application::update_workspace_area(int width_pixels, int height_pixels) {
    int bar_height = tab_bar_height();
    int border = border_padding(workspace_->theme().border_share, width_pixels, height_pixels - bar_height);
    Rect area = workspace_area(width_pixels, height_pixels, bar_height, std::max(config_.padding, border));
    workspace_->set_area(area, renderer_->cell_width(), renderer_->cell_height());
}

void Application::on_paint() {
    if (workspace_ == nullptr || renderer_ == nullptr) {
        return;
    }
    int width = 0;
    int height = 0;
    window_->client_size(width, height);
    SceneView scene = build_scene(*workspace_, width, tab_bar_height(), cursor_blink_on_);
    if (scene.theme.effect == ScreenEffect::Retro) {
        scene.effect_time_ms = monotonic_milliseconds();
    }
    if (idle_.is_idle(monotonic_milliseconds())) {
        scene.screensaver_running = true;
        scene.effect_time_ms = monotonic_milliseconds();
    }
    if (renaming_tab_) {
        scene.bar_prompt = utf16_from_utf8("Tab name: " + rename_buffer_ + "_");
    } else if (search_.active()) {
        scene.bar_prompt = utf16_from_utf8(search_.prompt());
    }
    bool painted = renderer_->paint(scene);
    if (!painted || (scene.screensaver_running && renderer_->paces_to_display())) {
        window_->invalidate();  // device was recreated, or the screensaver moves: draw the next picture at the next refresh
    }
}

void Application::on_client_resized(int width_pixels, int height_pixels) {
    if (workspace_ == nullptr || renderer_ == nullptr) {
        return;
    }
    renderer_->resize(width_pixels, height_pixels);
    update_workspace_area(width_pixels, height_pixels);
    window_->invalidate();
}

void Application::on_dpi_changed(int dpi) {
    if (workspace_ == nullptr || renderer_ == nullptr) {
        return;
    }
    log_info("application", "dpi changed to " + std::to_string(dpi));
    renderer_->set_font_size(scale_font_size_for_dpi(config_.font_size, dpi));
    int width = 0;
    int height = 0;
    window_->client_size(width, height);
    update_workspace_area(width, height);
    window_->invalidate();
}

void Application::on_wake() {
    remote_mailbox_.answer_pending(
        [this](const std::string& line) { return execute_remote_line(*workspace_, line); });
    if (workspace_->process_output()) {
        request_paint();
    }
    deliver_host_events();
    handle_update_events();
    if (workspace_->empty()) {
        window_->post_close();
    }
}

void Application::deliver_host_events() {
    std::optional<std::string> clipboard_text = workspace_->take_clipboard_write();
    while (clipboard_text.has_value()) {
        if (!set_clipboard_text(window_->native_handle(), clipboard_text.value())) {
            log_error("application", "OSC 52: could not write the clipboard");
        }
        clipboard_text = workspace_->take_clipboard_write();
    }
    int bells = workspace_->take_bell_count();
    if (bells > 0 && !window_->is_in_foreground()) {
        window_->request_attention();
    }
}

bool Application::any_visible_pane_synchronized() const {
    for (const PlacedPane& placed : workspace_->placed_panes()) {
        if (placed.pane->session.screen().modes().synchronized_output) {
            return true;
        }
    }
    return false;
}

void Application::request_paint() {
    if (paint_gate_.allow_paint(any_visible_pane_synchronized(), monotonic_milliseconds())) {
        paint_held_ = false;
        window_->invalidate();
    } else {
        paint_held_ = true;
    }
}

void Application::reload_config_if_saved() {
    if (config_watcher_ == nullptr || !config_watcher_->changed()) {
        return;
    }
    log_info("application", "witty.conf changed, reloading colors, cursor, padding and key bindings");
    config_ = with_live_settings(config_, load_config());
    idle_.set_minutes(config_.screensaver_minutes);
    idle_.note_activity(monotonic_milliseconds());
    window_->set_key_bindings(config_.key_bindings);
    window_->set_alt_sends_escape(config_.alt_sends_escape);
    workspace_->apply_config(config_);
    int width = 0;
    int height = 0;
    window_->client_size(width, height);
    update_workspace_area(width, height);
    window_->invalidate();
}

bool Application::wake_screensaver() {
    bool was_running = idle_.note_activity(monotonic_milliseconds());
    if (was_running) {
        window_->invalidate();
    }
    return was_running;
}

void Application::on_tick() {
    if (workspace_ == nullptr || workspace_->empty()) {
        return;
    }
    reload_config_if_saved();
    remember_last_folder();
    if (paint_held_) {
        request_paint();
    }
    Pane* pane = workspace_->focused_pane();
    bool blinking = pane != nullptr && pane->session.screen().modes().cursor_blink;
    bool phase = blinking ? cursor_blink_visible(monotonic_milliseconds()) : true;
    if (phase != cursor_blink_on_) {
        cursor_blink_on_ = phase;
        window_->invalidate();
    }
    ScreenEffect effect = workspace_->theme().effect;
    bool screensaver_running = idle_.is_idle(monotonic_milliseconds());
    unsigned wanted_tick_milliseconds = tick_milliseconds(screensaver_running || effect == ScreenEffect::Retro);
    if (wanted_tick_milliseconds != tick_milliseconds_) {
        tick_milliseconds_ = wanted_tick_milliseconds;
        window_->set_tick_milliseconds(tick_milliseconds_);
    }
    if (effect == ScreenEffect::Retro || screensaver_running) {
        window_->invalidate();  // moving looks never stand still: the old screen's flicker
    }
}

void Application::on_focus_changed(bool focused) {
    if (workspace_ == nullptr) {
        return;
    }
    Pane* pane = workspace_->focused_pane();
    if (pane != nullptr && pane->session.screen().modes().focus_reporting) {
        pane->session.send_input(focused ? "\x1b[I" : "\x1b[O");
    }
}

void Application::show_startup_error(const std::string& message) const {
    log_error("application", message);
    show_error_box("Witty", "Witty could not start:\n\n" + message);
}

void Application::set_start_directory(std::string start_directory) { start_directory_ = std::move(start_directory); }

void Application::set_start_command_line(std::wstring start_command_line) {
    start_command_line_ = std::move(start_command_line);
}

int Application::run() {
    enable_per_monitor_dpi();
    config_ = load_config();
    idle_.set_minutes(config_.screensaver_minutes);
    idle_.note_activity(monotonic_milliseconds());
    config_watcher_ = std::make_unique<ConfigWatcher>(default_config_path());
    window_->set_key_bindings(config_.key_bindings);
    window_->set_alt_sends_escape(config_.alt_sends_escape);
    if (!window_->create("Witty", config_.window_width, config_.window_height, make_handlers())) {
        show_startup_error("window creation failed, see log");
        return 1;
    }

    int width = 0;
    int height = 0;
    window_->client_size(width, height);
    try {
        renderer_ = create_renderer(window_->native_handle(), width, height,
                                    scale_font_size_for_dpi(config_.font_size, window_->dpi()), config_.font_family);
    } catch (const std::runtime_error& error) {
        show_startup_error(error.what());
        return 1;
    }

    std::wstring shell_command = find_default_shell_command();
    if (shell_command.empty()) {
        show_startup_error("no PowerShell found");
        return 1;
    }
    workspace_ = std::make_unique<Workspace>(config_, shell_command, [this] { window_->post_wake(); });
    workspace_->set_welcome_command(find_welcome_command(shell_command));
    update_workspace_area(width, height);
    std::string error;
    if (start_directory_.empty() && start_command_line_.empty()) {
        restore_saved_session();
    }
    if (workspace_->tab_count() == 0 && !start_command_line_.empty()) {
        if (!workspace_->open_exec_tab(start_command_line_, error, start_directory_)) {
            show_startup_error(error);
            return 1;
        }
    }
    if (workspace_->tab_count() == 0) {
        use_last_folder_as_start();
    }
    if (workspace_->tab_count() == 0 && !open_first_tab(error)) {
        show_startup_error(error);
        return 1;
    }

    std::string remote_error;
    if (!remote_server_->start(remote_endpoint_name(own_process_id()), remote_mailbox_, remote_error)) {
        log_error("application", "remote control disabled: " + remote_error);  // the terminal still works
    }
    start_update_check();
    window_->show();
    int exit_code = window_->run_message_loop();
    update_worker_.close();
    remote_mailbox_.answer_pending(
        [](const std::string&) { return json_error_reply("the terminal is closing"); });
    remote_server_->stop();
    save_session_if_enabled();
    workspace_->stop_all();
    if (restart_after_exit_) {
        launch_new_window();
    }
    return exit_code;
}

void Application::restore_saved_session() {
    if (!config_.restore_session) {
        return;
    }
    SavedSession session;
    std::string error;
    if (!load_session_file(default_session_path(), session, error)) {
        return;  // already logged; a normal first tab is opened instead
    }
    int restored = workspace_->restore_session(session, error);
    log_info("application", "session restored: " + std::to_string(restored) + " of " + std::to_string(session.tabs.size()) + " tabs");
}

void Application::save_session_if_enabled() {
    if (!config_.restore_session || workspace_->empty()) {
        return;
    }
    std::string error;
    save_session_file(default_session_path(), workspace_->capture_session(), error);  // failure is logged by the store
}

}  // namespace witty
