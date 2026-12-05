// MODULE: window/win32_window_dialogs
// RESPONSIBILITY: Win32Window services besides events: foreground check, taskbar flash, context menu, click time, modifier keys, message boxes.
// DEPENDS ON: window/win32_window.h, window/context_menu.h, text/text_encoding.h, log/log.h
// EXPOSES: see win32_window.h (is_in_foreground, request_attention, show_context_menu, double_click_milliseconds,
//          is_control_down, is_shift_down, is_alt_down, ask_yes_no, show_notice)
#include "window/win32_window.h"

#include "log/log.h"
#include "text/text_encoding.h"
#include "window/context_menu.h"

namespace witty {

bool Win32Window::is_in_foreground() const { return GetForegroundWindow() == window_; }

void Win32Window::request_attention() {
    FLASHWINFO flash{};
    flash.cbSize = sizeof(flash);
    flash.hwnd = window_;
    flash.dwFlags = FLASHW_TRAY | FLASHW_TIMERNOFG;
    FlashWindowEx(&flash);
}

std::optional<Command> Win32Window::show_context_menu(int client_x, int client_y) {
    POINT screen_position = {client_x, client_y};
    if (ClientToScreen(window_, &screen_position) == 0) {
        log_error("window", "context menu: cannot convert the mouse position, error " + std::to_string(GetLastError()));
        return std::nullopt;
    }
    return choose_context_menu_command(window_, screen_position.x, screen_position.y);
}

std::uint64_t Win32Window::double_click_milliseconds() const { return GetDoubleClickTime(); }

bool Win32Window::is_control_down() const { return (GetKeyState(VK_CONTROL) & 0x8000) != 0; }

bool Win32Window::is_shift_down() const { return (GetKeyState(VK_SHIFT) & 0x8000) != 0; }

bool Win32Window::is_alt_down() const { return (GetKeyState(VK_MENU) & 0x8000) != 0; }

bool Win32Window::ask_yes_no(const std::string& title, const std::string& question, DialogIcon icon) {
    UINT icon_flag = icon == DialogIcon::Question ? MB_ICONQUESTION : MB_ICONINFORMATION;
    int answer = MessageBoxW(window_, utf16_from_utf8(question).c_str(), utf16_from_utf8(title).c_str(),
                             MB_YESNO | icon_flag | MB_SETFOREGROUND);
    return answer == IDYES;
}

void Win32Window::show_notice(const std::string& title, const std::string& text) {
    MessageBoxW(window_, utf16_from_utf8(text).c_str(), utf16_from_utf8(title).c_str(),
                MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
}

}  // namespace witty
