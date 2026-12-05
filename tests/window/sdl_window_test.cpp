// MODULE: tests/window/sdl_window_test
// RESPONSIBILITY: Test SdlWindow with SDL's dummy video driver: events in become input, commands and mouse events.
// DEPENDS ON: window/sdl_window.h, window/sdl_key_map.h, render/software_renderer.h
// EXPOSES: main
#include <SDL.h>
#include <stdlib.h>

#include <cstring>
#include <string>
#include <vector>

#include "check.h"
#include "render/software_renderer.h"
#include "window/sdl_key_map.h"
#include "window/sdl_window.h"
#include "window/virtual_keys.h"

namespace {

void push_key(SDL_Keycode key, std::uint16_t modifiers) {
    SDL_Event event;
    SDL_zero(event);
    event.type = SDL_KEYDOWN;
    event.key.keysym.sym = key;
    event.key.keysym.mod = modifiers;
    SDL_PushEvent(&event);
}

void push_text(const char* text) {
    SDL_Event event;
    SDL_zero(event);
    event.type = SDL_TEXTINPUT;
    std::strncpy(event.text.text, text, sizeof(event.text.text) - 1);
    SDL_PushEvent(&event);
}

void push_mouse_button(std::uint32_t type, std::uint8_t button, int x, int y) {
    SDL_Event event;
    SDL_zero(event);
    event.type = type;
    event.button.button = button;
    event.button.x = x;
    event.button.y = y;
    SDL_PushEvent(&event);
}

void push_window_event(std::uint8_t kind, int data1, int data2) {
    SDL_Event event;
    SDL_zero(event);
    event.type = SDL_WINDOWEVENT;
    event.window.event = kind;
    event.window.data1 = data1;
    event.window.data2 = data2;
    SDL_PushEvent(&event);
}

int test_key_map() {
    CHECK(witty::virtual_key_from_sdl(SDLK_c) == 'C');
    CHECK(witty::virtual_key_from_sdl(SDLK_5) == '5');
    CHECK(witty::virtual_key_from_sdl(SDLK_UP) == witty::vk::UP);
    CHECK(witty::virtual_key_from_sdl(SDLK_F12) == witty::vk::F12);
    CHECK(witty::virtual_key_from_sdl(SDLK_RETURN) == witty::vk::RETURN);
    CHECK(witty::virtual_key_from_sdl(SDLK_LEFTBRACKET) == witty::vk::OEM_OPEN_BRACKET);
    CHECK(witty::virtual_key_from_sdl(SDLK_CAPSLOCK) == 0);
    return 0;
}

int test_events_reach_handlers() {
    witty::SdlWindow window;
    std::vector<std::string> inputs;
    std::vector<witty::Command> commands;
    std::vector<witty::MouseEvent> mouse_events;
    std::vector<int> wheel_notches;
    int wakes = 0;
    int resized_width = 0;
    witty::WindowHandlers handlers;
    handlers.on_input = [&](const std::string& bytes) { inputs.push_back(bytes); };
    handlers.on_command = [&](witty::Command command) { commands.push_back(command); };
    handlers.on_mouse = [&](const witty::MouseEvent& event) { mouse_events.push_back(event); };
    handlers.on_wheel = [&](int notches) { wheel_notches.push_back(notches); };
    handlers.on_wake = [&]() { ++wakes; };
    handlers.on_client_resized = [&](int width, int) { resized_width = width; };
    CHECK(window.create("Witty test", 400, 300, handlers));
    window.show();
    int width = 0;
    int height = 0;
    window.client_size(width, height);
    CHECK(width == 400 && height == 300);
    CHECK(window.dpi() > 0);

    push_key(SDLK_c, KMOD_LCTRL);
    push_key(SDLK_c, KMOD_LCTRL | KMOD_LSHIFT);
    push_key(SDLK_UP, KMOD_NONE);
    push_key(SDLK_RETURN, KMOD_NONE);
    push_key(SDLK_CAPSLOCK, KMOD_NONE);
    push_text("\xC3\xA9");
    push_mouse_button(SDL_MOUSEBUTTONDOWN, SDL_BUTTON_RIGHT, 12, 34);
    push_mouse_button(SDL_MOUSEBUTTONUP, SDL_BUTTON_RIGHT, 12, 34);
    SDL_Event wheel;
    SDL_zero(wheel);
    wheel.type = SDL_MOUSEWHEEL;
    wheel.wheel.y = 2;
    SDL_PushEvent(&wheel);
    push_window_event(SDL_WINDOWEVENT_SIZE_CHANGED, 640, 480);
    window.post_wake();
    window.post_close();
    CHECK(window.run_message_loop() == 0);

    CHECK(inputs.size() == 4);
    CHECK(inputs[0] == "\x03");
    CHECK(inputs[1] == "\x1b[A");
    CHECK(inputs[2] == "\r");
    CHECK(inputs[3] == "\xC3\xA9");
    CHECK(commands.size() == 1 && commands[0] == witty::Command::Copy);
    CHECK(mouse_events.size() == 2);
    CHECK(mouse_events[0].action == witty::MouseAction::Press && mouse_events[0].button == witty::MouseButton::Right);
    CHECK(mouse_events[0].x == 12 && mouse_events[0].y == 34);
    CHECK(mouse_events[1].action == witty::MouseAction::Release);
    CHECK(wheel_notches.size() == 1 && wheel_notches[0] == 2);
    CHECK(wakes == 1 && resized_width == 640);
    return 0;
}

int test_renderer_presents_into_the_window() {
    witty::SdlWindow window;
    witty::WindowHandlers handlers;
    CHECK(window.create("Witty test", 320, 160, handlers));
    window.show();
    witty::SoftwareRenderer renderer(window.native_handle(), 320, 160, 16.0f, "");
    witty::SceneView scene;
    scene.window_width = 320.0f;
    CHECK(renderer.paint(scene));
    return 0;
}

}  // namespace

int main() {
    setenv("SDL_VIDEODRIVER", "dummy", 1);  // no display server needed, results stay deterministic
    return test_key_map() + test_events_reach_handlers() + test_renderer_presents_into_the_window() == 0 ? 0 : 1;
}
