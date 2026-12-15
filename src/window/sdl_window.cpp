// MODULE: window/sdl_window
// RESPONSIBILITY: SdlWindow lifecycle, event loop, window events and window services.
// DEPENDS ON: window/sdl_window.h, window/dpi_scale.h, log/log.h
// EXPOSES: see sdl_window.h
#include "window/sdl_window.h"
#include "window/sdl_popup_menu.h"

#include <cmath>

#include "log/log.h"
#include "window/dpi_scale.h"

namespace witty {

SdlWindow::~SdlWindow() {
    if (window_ != nullptr) {
        SDL_DestroyWindow(window_);
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

bool SdlWindow::create(const std::string& title, int width, int height, const WindowHandlers& handlers) {
    handlers_ = handlers;
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        log_error("window", std::string("SDL_InitSubSystem failed: ") + SDL_GetError());
        return false;
    }
    // The window is made for OpenGL 3.3 core first (the GlRenderer needs that from the start); where that is not
    // possible (no GPU, the dummy driver) it is a plain window and the software renderer draws in it.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    window_ = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, width, height,
                               SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN | SDL_WINDOW_OPENGL);
    if (window_ == nullptr) {
        SDL_GL_ResetAttributes();
        window_ = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, width, height,
                                   SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN);
    }
    if (window_ == nullptr) {
        log_error("window", std::string("SDL_CreateWindow failed: ") + SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return false;
    }
    wake_event_type_ = SDL_RegisterEvents(2);
    if (wake_event_type_ == static_cast<std::uint32_t>(-1)) {
        log_error("window", std::string("SDL_RegisterEvents failed: ") + SDL_GetError());
        return false;
    }
    close_event_type_ = wake_event_type_ + 1;
    SDL_StartTextInput();
    return true;
}

void SdlWindow::show() {
    SDL_ShowWindow(window_);
    needs_paint_ = true;
}

void SdlWindow::client_size(int& width, int& height) const { SDL_GetWindowSize(window_, &width, &height); }

int SdlWindow::dpi() const {
    float diagonal_dpi = 0.0f;
    int display_index = SDL_GetWindowDisplayIndex(window_);
    if (display_index < 0 || SDL_GetDisplayDPI(display_index, &diagonal_dpi, nullptr, nullptr) != 0) {
        return kBaseDpi;  // not every display reports a dpi; 100% is the safe answer
    }
    return static_cast<int>(std::lround(diagonal_dpi));
}

void SdlWindow::post_wake() {
    SDL_Event event;
    SDL_zero(event);
    event.type = wake_event_type_;
    SDL_PushEvent(&event);
}

void SdlWindow::post_close() {
    SDL_Event event;
    SDL_zero(event);
    event.type = close_event_type_;
    SDL_PushEvent(&event);
}

bool SdlWindow::is_in_foreground() const { return (SDL_GetWindowFlags(window_) & SDL_WINDOW_INPUT_FOCUS) != 0; }

void SdlWindow::request_attention() { SDL_FlashWindow(window_, SDL_FLASH_UNTIL_FOCUSED); }

std::optional<Command> SdlWindow::show_context_menu(int client_x, int client_y) {
    return choose_popup_command(window_, client_x, client_y);
}

int SdlWindow::run_message_loop() {
    std::uint64_t last_tick = SDL_GetTicks64();
    while (!quit_) {
        SDL_Event event;
        // A picture is waiting (the screensaver asks for the next one at every refresh): only a moment of sleep, the vsync wait is in the paint.
        int wait_milliseconds = needs_paint_ ? 1 : static_cast<int>(tick_milliseconds_);
        if (SDL_WaitEventTimeout(&event, wait_milliseconds) != 0) {
            handle_event(event);
            while (SDL_PollEvent(&event) != 0) {
                handle_event(event);
            }
        }
        std::uint64_t now = SDL_GetTicks64();
        if (now - last_tick >= static_cast<std::uint64_t>(tick_milliseconds_)) {
            last_tick = now;
            if (handlers_.on_tick) {
                handlers_.on_tick();
            }
        }
        paint_if_needed();
    }
    return 0;
}

void SdlWindow::paint_if_needed() {
    if (!needs_paint_ || quit_) {
        return;
    }
    needs_paint_ = false;
    if (handlers_.on_paint) {
        int width = 0;
        int height = 0;
        client_size(width, height);
        handlers_.on_paint(width, height);
    }
}

void SdlWindow::handle_event(const SDL_Event& event) {
    if (event.type == wake_event_type_) {
        if (handlers_.on_wake) {
            handlers_.on_wake();
        }
        return;
    }
    if (event.type == close_event_type_) {
        quit_ = true;
        return;
    }
    switch (event.type) {
        case SDL_QUIT: quit_ = true; break;
        case SDL_WINDOWEVENT: handle_window_event(event.window); break;
        case SDL_KEYDOWN: handle_key_down(event.key); break;
        case SDL_TEXTINPUT: handle_text(event.text); break;
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP: handle_button(event.button); break;
        case SDL_MOUSEMOTION: handle_motion(event.motion); break;
        case SDL_MOUSEWHEEL:
            if (event.wheel.y != 0 && handlers_.on_wheel) {
                handlers_.on_wheel(event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -event.wheel.y : event.wheel.y);
            }
            break;
        default: break;
    }
}

void SdlWindow::handle_window_event(const SDL_WindowEvent& event) {
    switch (event.event) {
        case SDL_WINDOWEVENT_CLOSE: quit_ = true; break;
        case SDL_WINDOWEVENT_EXPOSED: needs_paint_ = true; break;
        case SDL_WINDOWEVENT_SIZE_CHANGED:
            if (handlers_.on_client_resized) {
                handlers_.on_client_resized(event.data1, event.data2);
            }
            needs_paint_ = true;
            break;
        case SDL_WINDOWEVENT_FOCUS_GAINED:
        case SDL_WINDOWEVENT_FOCUS_LOST:
            if (handlers_.on_focus_changed) {
                handlers_.on_focus_changed(event.event == SDL_WINDOWEVENT_FOCUS_GAINED);
            }
            break;
        case SDL_WINDOWEVENT_DISPLAY_CHANGED:
            if (handlers_.on_dpi_changed) {
                handlers_.on_dpi_changed(dpi());
            }
            break;
        default: break;
    }
}

}  // namespace witty
