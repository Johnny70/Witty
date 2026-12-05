// MODULE: window/win32_window
// RESPONSIBILITY: Implementation of the Win32 window.
// DEPENDS ON: window/win32_window.h
// EXPOSES: see win32_window.h
#include "window/win32_window.h"

#include <windowsx.h>

#include <utility>

#include "log/log.h"
#include "text/text_encoding.h"
#include "window/dpi_scale.h"
#include "window/window_class.h"

namespace witty {

namespace {

constexpr UINT_PTR kTickTimerId = 1;
constexpr UINT kStartTickMilliseconds = 100;  // until the application asks for another rate

}  // namespace

Win32Window::~Win32Window() {
    if (window_ != nullptr) {
        DestroyWindow(window_);
    }
}

HWND Win32Window::handle() const { return window_; }
NativeWindowHandle Win32Window::native_handle() const { return window_; }

bool Win32Window::create(const std::string& title, int width, int height,
                    const WindowHandlers& handlers) {
    handlers_ = handlers;
    HINSTANCE instance = GetModuleHandleW(nullptr);
    if (!register_window_class(instance, window_procedure)) {
        log_error("window", "RegisterClassExW failed (win32 error " +
                                std::to_string(GetLastError()) + ")");
        return false;
    }
    window_ = CreateWindowExW(0, kWindowClassName, utf16_from_utf8(title).c_str(), WS_OVERLAPPEDWINDOW,
                              CW_USEDEFAULT, CW_USEDEFAULT, width, height, nullptr, nullptr,
                              instance, this);
    if (window_ == nullptr) {
        log_error("window", "CreateWindowExW failed (win32 error " +
                                std::to_string(GetLastError()) + ")");
        return false;
    }
    // The size asked for is in 96 dpi units: scale it to the monitor the window opened on.
    int window_dpi = dpi();
    SetWindowPos(window_, nullptr, 0, 0, scale_for_dpi(width, window_dpi),
                 scale_for_dpi(height, window_dpi), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    if (SetTimer(window_, kTickTimerId, kStartTickMilliseconds, nullptr) == 0) {
        log_error("window", "SetTimer failed (win32 error " + std::to_string(GetLastError()) + ")");
        return false;
    }
    return true;
}

int Win32Window::dpi() const {
    UINT value = GetDpiForWindow(window_);
    return value == 0 ? kBaseDpi : static_cast<int>(value);
}

void Win32Window::set_key_bindings(std::vector<KeyBinding> bindings) { key_bindings_ = std::move(bindings); }

void Win32Window::set_alt_sends_escape(bool enabled) { alt_sends_escape_ = enabled; }

void Win32Window::show() { ShowWindow(window_, SW_SHOW); }

void Win32Window::invalidate() { InvalidateRect(window_, nullptr, FALSE); }

void Win32Window::set_tick_milliseconds(unsigned milliseconds) {
    if (SetTimer(window_, kTickTimerId, milliseconds, nullptr) == 0) {
        log_error("window", "SetTimer failed (win32 error " + std::to_string(GetLastError()) + ")");
    }
}

void Win32Window::client_size(int& width, int& height) const {
    RECT area = {};
    GetClientRect(window_, &area);
    width = area.right - area.left;
    height = area.bottom - area.top;
}

int Win32Window::run_message_loop() {
    MSG message = {};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return static_cast<int>(message.wParam);
}

void Win32Window::post_wake() { PostMessageW(window_, WM_APP, 0, 0); }

void Win32Window::post_close() { PostMessageW(window_, WM_CLOSE, 0, 0); }

LRESULT CALLBACK Win32Window::window_procedure(HWND window, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_NCCREATE) {
        auto* creation = reinterpret_cast<CREATESTRUCTW*>(l);
        SetWindowLongPtrW(window, GWLP_USERDATA,
                          reinterpret_cast<LONG_PTR>(creation->lpCreateParams));
    }
    auto* self = reinterpret_cast<Win32Window*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (self == nullptr) {
        return DefWindowProcW(window, message, w, l);
    }
    return self->handle_message(window, message, w, l);
}

LRESULT Win32Window::handle_message(HWND window, UINT message, WPARAM w, LPARAM l) {
    switch (message) {
        case WM_PAINT: handle_paint(window); return 0;
        case WM_ERASEBKGND: return 1;
        case WM_LBUTTONDOWN: return handle_button_down(window, MouseButton::Left, l);
        case WM_MBUTTONDOWN: return handle_button_down(window, MouseButton::Middle, l);
        case WM_RBUTTONDOWN: return handle_button_down(window, MouseButton::Right, l);
        case WM_LBUTTONUP: return handle_button_up(MouseButton::Left, w, l);
        case WM_MBUTTONUP: return handle_button_up(MouseButton::Middle, w, l);
        case WM_RBUTTONUP: return handle_button_up(MouseButton::Right, w, l);
        case WM_MOUSEMOVE:
            handle_mouse(MouseAction::Move, held_button(w), l);
            return 0;
        case WM_MOUSEWHEEL: handle_wheel(w); return 0;
        case WM_SIZE:
            if (w != SIZE_MINIMIZED && handlers_.on_client_resized) {
                handlers_.on_client_resized(LOWORD(l), HIWORD(l));
            }
            return 0;
        case WM_DPICHANGED: {
            const RECT* suggested = reinterpret_cast<const RECT*>(l);
            SetWindowPos(window, nullptr, suggested->left, suggested->top,
                         suggested->right - suggested->left, suggested->bottom - suggested->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            if (handlers_.on_dpi_changed) {
                handlers_.on_dpi_changed(HIWORD(w));
            }
            return 0;
        }
        case WM_CHAR: handle_character(w); return 0;
        case WM_SYSCHAR: handle_system_character(w); return 0;
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
            if (handle_key_down(w, l)) {
                return 0;
            }
            break;
        case WM_KEYUP:
        case WM_SYSKEYUP:
            handle_key_up(w, l);
            suppress_next_char_ = false;
            break;
        case WM_TIMER:
            if (w == kTickTimerId && handlers_.on_tick) {
                handlers_.on_tick();
            }
            return 0;
        case WM_SETFOCUS:
        case WM_KILLFOCUS:
            if (handlers_.on_focus_changed) {
                handlers_.on_focus_changed(message == WM_SETFOCUS);
            }
            return 0;
        case WM_APP:
            if (handlers_.on_wake) {
                handlers_.on_wake();
            }
            return 0;
        case WM_DESTROY: PostQuitMessage(0); return 0;
        case WM_NCDESTROY:
            SetWindowLongPtrW(window, GWLP_USERDATA, 0);
            window_ = nullptr;
            break;
        default: break;
    }
    return DefWindowProcW(window, message, w, l);
}

void Win32Window::handle_paint(HWND window) {
    PAINTSTRUCT paint = {};
    BeginPaint(window, &paint);
    int width = 0;
    int height = 0;
    client_size(width, height);
    if (handlers_.on_paint) {
        handlers_.on_paint(width, height);
    }
    EndPaint(window, &paint);
}

}  // namespace witty
