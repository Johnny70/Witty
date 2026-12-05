// MODULE: window/sdl_window_dialogs
// RESPONSIBILITY: SdlWindow dialogs plus the free functions of window.h for Linux.
// DEPENDS ON: window/sdl_window.h, log/log.h
// EXPOSES: SdlWindow::ask_yes_no, SdlWindow::show_notice, create_window, enable_per_monitor_dpi, show_error_box
#include "log/log.h"
#include "window/sdl_window.h"

namespace witty {

namespace {

constexpr int kNoButtonId = 0;
constexpr int kYesButtonId = 1;

}  // namespace

bool SdlWindow::ask_yes_no(const std::string& title, const std::string& question, DialogIcon icon) {
    const SDL_MessageBoxButtonData buttons[] = {
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, kNoButtonId, "No"},
        {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, kYesButtonId, "Yes"},
    };
    SDL_MessageBoxData box = {};
    box.flags = icon == DialogIcon::Question ? SDL_MESSAGEBOX_WARNING : SDL_MESSAGEBOX_INFORMATION;
    box.window = window_;
    box.title = title.c_str();
    box.message = question.c_str();
    box.numbuttons = 2;
    box.buttons = buttons;
    int chosen = kNoButtonId;
    if (SDL_ShowMessageBox(&box, &chosen) != 0) {
        log_error("window", std::string("SDL_ShowMessageBox failed: ") + SDL_GetError());
        return false;
    }
    return chosen == kYesButtonId;
}

void SdlWindow::show_notice(const std::string& title, const std::string& text) {
    if (SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title.c_str(), text.c_str(), window_) != 0) {
        log_error("window", std::string("SDL_ShowSimpleMessageBox failed: ") + SDL_GetError());
    }
}

std::unique_ptr<Window> create_window() { return std::make_unique<SdlWindow>(); }

void enable_per_monitor_dpi() {}  // SDL reports the dpi of the display itself

void show_error_box(const std::string& title, const std::string& text) {
    log_error("window", title + ": " + text);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title.c_str(), text.c_str(), nullptr);
}

}  // namespace witty
