// MODULE: window/win32_window
// RESPONSIBILITY: The Win32 implementation of Window: message loop, keyboard, mouse, paint and resize events.
// DEPENDS ON: window/window_events.h, window/key_translator.h, window/command_translator.h,
//             window/character_assembler.h, window/wheel_accumulator.h, log/log.h
// EXPOSES: Win32Window
#pragma once

#include <windows.h>

#include <optional>
#include <string>
#include <vector>

#include "window/character_assembler.h"
#include "window/key_binding.h"
#include "window/wheel_accumulator.h"
#include "window/window.h"
#include "window/window_events.h"

namespace witty {

class Win32Window final : public Window {
public:
    Win32Window() = default;
    ~Win32Window() override;
    Win32Window(const Win32Window&) = delete;
    Win32Window& operator=(const Win32Window&) = delete;

    // Returns false (and logs) on failure. The window starts hidden.
    bool create(const std::string& title, int width, int height, const WindowHandlers& handlers) override;
    HWND handle() const;
    NativeWindowHandle native_handle() const override;
    // Shortcuts from the config; they win over the built-in ones. Set before the window is used.
    void set_key_bindings(std::vector<KeyBinding> bindings) override;
    // Alt+character sends ESC and the character (Meta) when true; otherwise Windows handles it.
    void set_alt_sends_escape(bool enabled) override;
    void show() override;
    void invalidate() override;
    void set_tick_milliseconds(unsigned milliseconds) override;
    void client_size(int& width, int& height) const override;
    // Dots per inch of the monitor the window is on (96 = 100%).
    int dpi() const override;
    int run_message_loop() override;

    // Thread-safe: triggers on_wake on the UI thread / closes the window.
    void post_wake() override;
    void post_close() override;

    bool is_in_foreground() const override;
    void request_attention() override;
    std::optional<Command> show_context_menu(int client_x, int client_y) override;
    std::uint64_t double_click_milliseconds() const override;
    bool is_control_down() const override;
    bool is_shift_down() const override;
    bool is_alt_down() const override;
    bool ask_yes_no(const std::string& title, const std::string& question, DialogIcon icon) override;
    void show_notice(const std::string& title, const std::string& text) override;

private:
    static LRESULT CALLBACK window_procedure(HWND window, UINT message, WPARAM w, LPARAM l);
    LRESULT handle_message(HWND window, UINT message, WPARAM w, LPARAM l);
    void handle_paint(HWND window);
    void handle_character(WPARAM character);
    void handle_system_character(WPARAM character);
    bool handle_key_down(WPARAM virtual_key, LPARAM key_info);
    void handle_key_up(WPARAM virtual_key, LPARAM key_info);
    static MouseButton held_button(WPARAM key_state);
    LRESULT handle_button_down(HWND window, MouseButton button, LPARAM position);
    LRESULT handle_button_up(MouseButton button, WPARAM key_state, LPARAM position);
    void handle_mouse(MouseAction action, MouseButton button, LPARAM position);
    void handle_wheel(WPARAM wheel_data);
    void send_input(const std::string& bytes);

    HWND window_ = nullptr;
    WindowHandlers handlers_;
    std::vector<KeyBinding> key_bindings_;
    bool alt_sends_escape_ = true;
    CharacterAssembler characters_;
    WheelAccumulator wheel_{WHEEL_DELTA};
    bool suppress_next_char_ = false;  // Ctrl+Shift+C/V also produce a control WM_CHAR
};

}  // namespace witty
