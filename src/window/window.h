// MODULE: window/window
// RESPONSIBILITY: The top-level window the application talks to: events in, a few window services out. One implementation per platform.
// DEPENDS ON: window/window_events.h, window/key_binding.h, window/native_window_handle.h
// EXPOSES: Window, DialogIcon, create_window, enable_per_monitor_dpi, show_error_box
#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "window/key_binding.h"
#include "window/native_window_handle.h"
#include "window/window_events.h"

namespace witty {

enum class DialogIcon { Question, Information };

class Window {
public:
    virtual ~Window() = default;

    // `title` is UTF-8. Returns false (and logs) on failure. The window starts hidden.
    virtual bool create(const std::string& title, int width, int height, const WindowHandlers& handlers) = 0;
    // The platform window, for the clipboard and other platform services.
    virtual NativeWindowHandle native_handle() const = 0;
    // Shortcuts from the config; they win over the built-in ones. Set before the window is used.
    virtual void set_key_bindings(std::vector<KeyBinding> bindings) = 0;
    // Alt+character sends ESC and the character (Meta) when true; otherwise the system handles it.
    virtual void set_alt_sends_escape(bool enabled) = 0;
    virtual void show() = 0;
    virtual void invalidate() = 0;
    // How often on_tick runs (a timer: about 15 ms is the finest the system gives). Applies at once.
    virtual void set_tick_milliseconds(unsigned milliseconds) = 0;
    virtual void client_size(int& width, int& height) const = 0;
    // Dots per inch of the monitor the window is on (96 = 100%).
    virtual int dpi() const = 0;
    // Runs until the window closes. Returns the exit code.
    virtual int run_message_loop() = 0;

    // Thread-safe: triggers on_wake on the UI thread / closes the window.
    virtual void post_wake() = 0;
    virtual void post_close() = 0;

    // True when the window has the keyboard focus of the desktop.
    virtual bool is_in_foreground() const = 0;
    // Asks for the user's attention without taking focus (taskbar flash).
    virtual void request_attention() = 0;
    // Shows the right-click menu at a client position and waits. nullopt when dismissed or it failed (logged).
    virtual std::optional<Command> show_context_menu(int client_x, int client_y) = 0;
    // Longest time between two clicks that still count as a double click.
    virtual std::uint64_t double_click_milliseconds() const = 0;
    // Keyboard state right now, independent of any event.
    virtual bool is_control_down() const = 0;
    virtual bool is_shift_down() const = 0;
    virtual bool is_alt_down() const = 0;
    // Modal question; true = yes. `title` and `question` are UTF-8.
    virtual bool ask_yes_no(const std::string& title, const std::string& question, DialogIcon icon) = 0;
    // Modal message with an OK button. `title` and `text` are UTF-8.
    virtual void show_notice(const std::string& title, const std::string& text) = 0;
};

// Creates the window class of this platform (not yet shown).
std::unique_ptr<Window> create_window();

// Call once before the first window: windows are then sharp on every monitor (per-monitor DPI). Failure is logged.
void enable_per_monitor_dpi();

// Modal error message without a window (startup failures). `text` is UTF-8.
void show_error_box(const std::string& title, const std::string& text);

}  // namespace witty
