// MODULE: window/win32_window_mouse
// RESPONSIBILITY: Win32Window methods that turn mouse button, move and wheel messages into events.
// DEPENDS ON: window/win32_window.h
// EXPOSES: see win32_window.h (held_button, handle_button_down, handle_button_up, handle_mouse, handle_wheel)
#include <windowsx.h>

#include "window/win32_window.h"

namespace witty {

MouseButton Win32Window::held_button(WPARAM key_state) {
    if ((key_state & MK_LBUTTON) != 0) {
        return MouseButton::Left;
    }
    if ((key_state & MK_MBUTTON) != 0) {
        return MouseButton::Middle;
    }
    if ((key_state & MK_RBUTTON) != 0) {
        return MouseButton::Right;
    }
    return MouseButton::None;
}

LRESULT Win32Window::handle_button_down(HWND window, MouseButton button, LPARAM position) {
    SetCapture(window);
    handle_mouse(MouseAction::Press, button, position);
    return 0;
}

LRESULT Win32Window::handle_button_up(MouseButton button, WPARAM key_state, LPARAM position) {
    constexpr WPARAM kAnyButton = MK_LBUTTON | MK_MBUTTON | MK_RBUTTON;
    if ((key_state & kAnyButton) == 0) {
        ReleaseCapture();  // the last button went up
    }
    handle_mouse(MouseAction::Release, button, position);
    return 0;
}

void Win32Window::handle_mouse(MouseAction action, MouseButton button, LPARAM position) {
    if (handlers_.on_mouse) {
        MouseEvent event;
        event.action = action;
        event.x = GET_X_LPARAM(position);
        event.y = GET_Y_LPARAM(position);
        event.button = button;
        handlers_.on_mouse(event);
    }
}

void Win32Window::handle_wheel(WPARAM wheel_data) {
    int notches = wheel_.add(GET_WHEEL_DELTA_WPARAM(wheel_data));
    if (notches != 0 && handlers_.on_wheel) {
        handlers_.on_wheel(notches);
    }
}

}  // namespace witty
