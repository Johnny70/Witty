// MODULE: window/sdl_window
// RESPONSIBILITY: The Window of Linux: an SDL2 window with its event loop, keyboard, mouse and dialogs.
// DEPENDS ON: window/window.h, SDL2
// EXPOSES: SdlWindow
#pragma once

#include <SDL.h>

#include <atomic>

#include "window/window.h"

namespace witty {

class SdlWindow : public Window {
public:
    SdlWindow() = default;
    ~SdlWindow() override;
    SdlWindow(const SdlWindow&) = delete;
    SdlWindow& operator=(const SdlWindow&) = delete;

    bool create(const std::string& title, int width, int height, const WindowHandlers& handlers) override;
    NativeWindowHandle native_handle() const override { return window_; }
    void set_key_bindings(std::vector<KeyBinding> bindings) override { key_bindings_ = std::move(bindings); }
    void set_alt_sends_escape(bool enabled) override { alt_sends_escape_ = enabled; }
    void show() override;
    void invalidate() override { needs_paint_ = true; }
    void set_tick_milliseconds(unsigned milliseconds) override { tick_milliseconds_ = milliseconds; }
    void client_size(int& width, int& height) const override;
    int dpi() const override;
    int run_message_loop() override;
    void post_wake() override;
    void post_close() override;
    bool is_in_foreground() const override;
    void request_attention() override;
    std::optional<Command> show_context_menu(int client_x, int client_y) override;
    std::uint64_t double_click_milliseconds() const override { return 500; }
    bool is_control_down() const override { return (SDL_GetModState() & KMOD_CTRL) != 0; }
    bool is_shift_down() const override { return (SDL_GetModState() & KMOD_SHIFT) != 0; }
    bool is_alt_down() const override { return (SDL_GetModState() & KMOD_ALT) != 0; }
    bool ask_yes_no(const std::string& title, const std::string& question, DialogIcon icon) override;
    void show_notice(const std::string& title, const std::string& text) override;

private:
    void handle_event(const SDL_Event& event);
    void handle_window_event(const SDL_WindowEvent& event);
    void handle_key_down(const SDL_KeyboardEvent& event);
    void handle_text(const SDL_TextInputEvent& event);
    void handle_button(const SDL_MouseButtonEvent& event);
    void handle_motion(const SDL_MouseMotionEvent& event);
    void send_input(const std::string& bytes);
    void paint_if_needed();

    SDL_Window* window_ = nullptr;
    WindowHandlers handlers_;
    std::vector<KeyBinding> key_bindings_;
    bool alt_sends_escape_ = true;
    bool needs_paint_ = false;
    unsigned tick_milliseconds_ = 100;  // until the application asks for another rate
    bool quit_ = false;
    int buttons_down_ = 0;
    std::uint32_t wake_event_type_ = 0;
    std::uint32_t close_event_type_ = 0;
};

}  // namespace witty
