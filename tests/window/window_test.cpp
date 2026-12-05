// MODULE: tests/window/window_test
// RESPONSIBILITY: Test that a hidden Window forwards keyboard and wake messages to handlers.
// DEPENDS ON: window/win32_window.h
// EXPOSES: main
#include <memory>
#include <string>

#include "check.h"
#include "window/win32_window.h"

namespace {

int test_character_and_key_messages_reach_handler() {
    std::string received;
    int wake_count = 0;
    witty::WindowHandlers handlers;
    handlers.on_input = [&](const std::string& bytes) { received += bytes; };
    handlers.on_wake = [&] { ++wake_count; };

    witty::Win32Window window;
    CHECK(window.create("test", 400, 300, handlers));

    SendMessageW(window.handle(), WM_CHAR, 'a', 0);
    SendMessageW(window.handle(), WM_CHAR, 0x20AC, 0);
    SendMessageW(window.handle(), WM_CHAR, 0xD83D, 0);
    SendMessageW(window.handle(), WM_CHAR, 0xDE00, 0);
    CHECK(received == "a\xE2\x82\xAC\xF0\x9F\x98\x80");

    received.clear();
    SendMessageW(window.handle(), WM_KEYDOWN, VK_UP, 0);
    CHECK(received == "\x1b[A");

    SendMessageW(window.handle(), WM_APP, 0, 0);
    CHECK(wake_count == 1);
    return 0;
}

int test_lone_low_surrogate_is_dropped() {
    std::string received;
    witty::WindowHandlers handlers;
    handlers.on_input = [&](const std::string& bytes) { received += bytes; };
    witty::Win32Window window;
    CHECK(window.create("test", 400, 300, handlers));
    SendMessageW(window.handle(), WM_CHAR, 0xDE00, 0);
    CHECK(received.empty());
    return 0;
}

int test_mouse_and_wheel_messages_reach_handlers() {
    witty::MouseEvent last_event;
    int mouse_count = 0;
    int wheel_total = 0;
    witty::WindowHandlers handlers;
    handlers.on_mouse = [&](const witty::MouseEvent& event) {
        last_event = event;
        ++mouse_count;
    };
    handlers.on_wheel = [&](int notches) { wheel_total += notches; };
    witty::Win32Window window;
    CHECK(window.create("test", 400, 300, handlers));

    SendMessageW(window.handle(), WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(12, 34));
    CHECK(last_event.action == witty::MouseAction::Press && last_event.x == 12 &&
          last_event.y == 34);
    SendMessageW(window.handle(), WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(20, 40));
    CHECK(last_event.action == witty::MouseAction::Move && last_event.x == 20);
    CHECK(last_event.button == witty::MouseButton::Left);
    SendMessageW(window.handle(), WM_MOUSEMOVE, 0, MAKELPARAM(99, 99));
    CHECK(mouse_count == 3);  // a move without a button is reported too, for ?1003
    CHECK(last_event.action == witty::MouseAction::Move && last_event.button == witty::MouseButton::None);
    SendMessageW(window.handle(), WM_LBUTTONUP, 0, MAKELPARAM(21, 41));
    CHECK(last_event.action == witty::MouseAction::Release && last_event.button == witty::MouseButton::Left);
    SendMessageW(window.handle(), WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(1, 2));
    CHECK(last_event.action == witty::MouseAction::Press && last_event.button == witty::MouseButton::Right);
    SendMessageW(window.handle(), WM_MBUTTONDOWN, MK_MBUTTON | MK_RBUTTON, MAKELPARAM(1, 2));
    CHECK(last_event.button == witty::MouseButton::Middle);
    SendMessageW(window.handle(), WM_MOUSEMOVE, MK_RBUTTON, MAKELPARAM(3, 4));
    CHECK(last_event.button == witty::MouseButton::Right);
    SendMessageW(window.handle(), WM_RBUTTONUP, 0, MAKELPARAM(3, 4));
    SendMessageW(window.handle(), WM_MBUTTONUP, 0, MAKELPARAM(3, 4));

    SendMessageW(window.handle(), WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), 0);
    SendMessageW(window.handle(), WM_MOUSEWHEEL, MAKEWPARAM(0, -WHEEL_DELTA / 2), 0);
    CHECK(wheel_total == 1);  // half notch is kept until it completes a notch
    SendMessageW(window.handle(), WM_MOUSEWHEEL, MAKEWPARAM(0, -WHEEL_DELTA / 2), 0);
    CHECK(wheel_total == 0);  // the second half completes the backwards notch
    return 0;
}

int test_paint_reports_client_size() {
    int width = 0;
    int height = 0;
    witty::WindowHandlers handlers;
    handlers.on_paint = [&](int paint_width, int paint_height) {
        width = paint_width;
        height = paint_height;
    };
    witty::Win32Window window;
    CHECK(window.create("test", 400, 300, handlers));
    SendMessageW(window.handle(), WM_PAINT, 0, 0);
    CHECK(width > 0 && height > 0);
    return 0;
}

int test_created_through_the_factory_is_a_window_that_is_not_in_front() {
    std::unique_ptr<witty::Window> window = witty::create_window();
    CHECK(window->create("factory test", 400, 300, witty::WindowHandlers{}));
    CHECK(window->native_handle() != nullptr);
    CHECK(!window->is_in_foreground());  // never shown, so it cannot have the focus
    window->request_attention();         // must not fail on a hidden window
    int width = 0;
    int height = 0;
    window->client_size(width, height);
    CHECK(width > 0 && height > 0);
    return 0;
}

}  // namespace

int main() {
    int failures = test_character_and_key_messages_reach_handler() +
                   test_lone_low_surrogate_is_dropped() +
                   test_mouse_and_wheel_messages_reach_handlers() + test_paint_reports_client_size() +
                   test_created_through_the_factory_is_a_window_that_is_not_in_front();
    return failures == 0 ? 0 : 1;
}
