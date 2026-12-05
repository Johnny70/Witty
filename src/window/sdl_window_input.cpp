// MODULE: window/sdl_window_input
// RESPONSIBILITY: SdlWindow methods that turn keyboard, text and mouse events into bytes, commands and mouse events.
// DEPENDS ON: window/sdl_window.h, window/sdl_key_map.h, window/key_translator.h, window/command_translator.h,
//             window/control_keys.h
// EXPOSES: see sdl_window.h (handle_key_down, handle_text, handle_button, handle_motion, send_input)
#include <optional>

#include "window/command_translator.h"
#include "window/control_keys.h"
#include "window/key_translator.h"
#include "window/sdl_key_map.h"
#include "window/sdl_window.h"

namespace witty {

namespace {

constexpr char kEscape = '\x1b';

MouseButton mouse_button_from_sdl(std::uint8_t button) {
    switch (button) {
        case SDL_BUTTON_MIDDLE: return MouseButton::Middle;
        case SDL_BUTTON_RIGHT: return MouseButton::Right;
        default: return MouseButton::Left;
    }
}

MouseButton held_button(std::uint32_t button_state) {
    if ((button_state & SDL_BUTTON_LMASK) != 0) {
        return MouseButton::Left;
    }
    if ((button_state & SDL_BUTTON_MMASK) != 0) {
        return MouseButton::Middle;
    }
    if ((button_state & SDL_BUTTON_RMASK) != 0) {
        return MouseButton::Right;
    }
    return MouseButton::None;
}

}  // namespace

void SdlWindow::send_input(const std::string& bytes) {
    if (!bytes.empty() && handlers_.on_input) {
        handlers_.on_input(bytes);
    }
}

void SdlWindow::handle_key_down(const SDL_KeyboardEvent& event) {
    unsigned key = virtual_key_from_sdl(event.keysym.sym);
    if (key == 0) {
        return;  // the character arrives as text input
    }
    bool ctrl_down = (event.keysym.mod & KMOD_CTRL) != 0;
    bool shift_down = (event.keysym.mod & KMOD_SHIFT) != 0;
    bool alt_down = (event.keysym.mod & KMOD_ALT) != 0;
    if (!alt_down) {
        std::optional<Command> command = translate_command(key, ctrl_down, shift_down, key_bindings_);
        if (command.has_value()) {
            if (handlers_.on_command) {
                handlers_.on_command(command.value());
            }
            return;
        }
    }
    bool application_cursor_keys = handlers_.application_cursor_keys && handlers_.application_cursor_keys();
    std::string bytes = translate_virtual_key(key, ctrl_down, shift_down, alt_down, application_cursor_keys);
    if (bytes.empty()) {
        bytes = translate_control_key(key, ctrl_down, shift_down, alt_down);
    }
    send_input(bytes);
}

void SdlWindow::handle_text(const SDL_TextInputEvent& event) {
    SDL_Keymod modifiers = SDL_GetModState();
    if ((modifiers & KMOD_CTRL) != 0) {
        return;  // Ctrl+key was already handled as a key press
    }
    std::string text = event.text;
    if ((modifiers & KMOD_ALT) != 0 && alt_sends_escape_) {
        text = std::string(1, kEscape) + text;
    }
    send_input(text);
}

void SdlWindow::handle_button(const SDL_MouseButtonEvent& event) {
    bool is_press = event.type == SDL_MOUSEBUTTONDOWN;
    buttons_down_ += is_press ? 1 : -1;
    if (buttons_down_ < 0) {
        buttons_down_ = 0;
    }
    SDL_CaptureMouse(buttons_down_ > 0 ? SDL_TRUE : SDL_FALSE);  // keep drags going outside the window
    if (!handlers_.on_mouse) {
        return;
    }
    MouseEvent mouse;
    mouse.action = is_press ? MouseAction::Press : MouseAction::Release;
    mouse.x = event.x;
    mouse.y = event.y;
    mouse.button = mouse_button_from_sdl(event.button);
    handlers_.on_mouse(mouse);
}

void SdlWindow::handle_motion(const SDL_MouseMotionEvent& event) {
    if (!handlers_.on_mouse) {
        return;
    }
    MouseEvent mouse;
    mouse.action = MouseAction::Move;
    mouse.x = event.x;
    mouse.y = event.y;
    mouse.button = held_button(event.state);
    handlers_.on_mouse(mouse);
}

}  // namespace witty
