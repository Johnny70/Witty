// MODULE: window/win32_window_input
// RESPONSIBILITY: Win32Window methods that turn keyboard messages into bytes or commands.
// DEPENDS ON: window/win32_window.h, window/key_translator.h, window/command_translator.h
// EXPOSES: see win32_window.h (handle_character, handle_key_down, send_input)
#include <optional>

#include "window/alt_meta.h"
#include "window/command_translator.h"
#include "window/key_translator.h"
#include "window/kitty_key_map.h"
#include "window/win32_window.h"

namespace witty {

namespace {

bool is_key_down(int virtual_key) { return (GetKeyState(virtual_key) & 0x8000) != 0; }

}  // namespace

void Win32Window::handle_character(WPARAM character) {
    if (suppress_next_char_) {
        suppress_next_char_ = false;
        return;
    }
    std::string utf8;
    if (characters_.feed(static_cast<wchar_t>(character), utf8)) {
        send_input(utf8);
    }
}

void Win32Window::handle_system_character(WPARAM character) {
    if (suppress_next_char_) {
        suppress_next_char_ = false;
        return;
    }
    std::string bytes = alt_sends_escape_ ? encode_alt_character(static_cast<wchar_t>(character)) : "";
    if (bytes.empty()) {
        DefWindowProcW(window_, WM_SYSCHAR, character, 0);  // Alt+Space and friends keep their Windows meaning
        return;
    }
    send_input(bytes);
}

bool Win32Window::handle_key_down(WPARAM virtual_key, LPARAM key_info) {
    unsigned key = static_cast<unsigned>(virtual_key);
    bool ctrl_down = is_key_down(VK_CONTROL);
    bool shift_down = is_key_down(VK_SHIFT);
    bool alt_down = is_key_down(VK_MENU);
    if (is_alt_gr(ctrl_down, alt_down)) {
        ctrl_down = false;  // AltGr makes text; it is neither Ctrl nor Alt
        alt_down = false;
    }
    std::optional<Command> command;
    if (!alt_down) {
        command = translate_command(key, ctrl_down, shift_down, key_bindings_);
    }
    if (command.has_value()) {
        suppress_next_char_ = ctrl_down;
        if (handlers_.on_command) {
            handlers_.on_command(command.value());
        }
        return true;
    }
    int keyboard_flags = handlers_.keyboard_flags ? handlers_.keyboard_flags() : 0;
    if (keyboard_flags != 0) {
        constexpr LPARAM kWasDownBit = 1 << 30;
        constexpr LPARAM kScanCodeShift = 16;
        KittyEventType type = (key_info & kWasDownBit) != 0 ? KittyEventType::Repeat : KittyEventType::Press;
        unsigned scan_code = static_cast<unsigned>((key_info >> kScanCodeShift) & 0xFF);
        std::optional<KittyKeyEvent> event = build_kitty_event(key, scan_code, type);
        std::string kitty_bytes = event.has_value() ? encode_kitty_key(event.value(), keyboard_flags) : "";
        if (!kitty_bytes.empty()) {
            suppress_next_char_ = true;  // the matching WM_CHAR would repeat the key as plain text
            send_input(kitty_bytes);
            return true;
        }
    }
    bool application_cursor_keys =
        handlers_.application_cursor_keys && handlers_.application_cursor_keys();
    std::string bytes = translate_virtual_key(key, ctrl_down, shift_down, alt_down, application_cursor_keys);
    if (bytes.empty()) {
        return false;
    }
    send_input(bytes);
    return true;
}

void Win32Window::handle_key_up(WPARAM virtual_key, LPARAM key_info) {
    int keyboard_flags = handlers_.keyboard_flags ? handlers_.keyboard_flags() : 0;
    if (keyboard_flags == 0) {
        return;
    }
    constexpr LPARAM kScanCodeShift = 16;
    unsigned scan_code = static_cast<unsigned>((key_info >> kScanCodeShift) & 0xFF);
    std::optional<KittyKeyEvent> event =
        build_kitty_event(static_cast<unsigned>(virtual_key), scan_code, KittyEventType::Release);
    if (event.has_value()) {
        send_input(encode_kitty_key(event.value(), keyboard_flags));
    }
}

void Win32Window::send_input(const std::string& bytes) {
    if (!bytes.empty() && handlers_.on_input) {
        handlers_.on_input(bytes);
    }
}

}  // namespace witty
