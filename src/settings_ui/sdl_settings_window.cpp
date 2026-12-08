// MODULE: settings_ui/sdl_settings_window
// RESPONSIBILITY: Implementation of the SDL settings window: window, font, event translation and the loop.
// DEPENDS ON: settings_ui/sdl_settings_window.h, settings_ui/config_opener.h, config/custom_themes.h, log/log.h
// EXPOSES: see sdl_settings_window.h
#include "settings_ui/sdl_settings_window.h"

#include <SDL.h>

#include <cmath>
#include <memory>
#include <optional>
#include <string>

#include "config/custom_themes.h"
#include "log/log.h"
#include "render/font_locator_posix.h"
#include "render/freetype_font.h"
#include "render/sdl_presenter.h"
#include "settings_ui/config_opener.h"
#include "settings_ui/settings_panel.h"

namespace witty {

namespace {

constexpr int kStartWidth = 960;
constexpr int kStartHeight = 680;
constexpr int kBaseFontPixels = 15;
constexpr int kTickMilliseconds = 500;

std::optional<PanelKey> panel_key_from(SDL_Keycode key) {
    switch (key) {
        case SDLK_RETURN: case SDLK_KP_ENTER: return PanelKey::Enter;
        case SDLK_ESCAPE: return PanelKey::Escape;
        case SDLK_BACKSPACE: return PanelKey::Backspace;
        case SDLK_DELETE: return PanelKey::Delete;
        case SDLK_LEFT: return PanelKey::Left;
        case SDLK_RIGHT: return PanelKey::Right;
        case SDLK_UP: return PanelKey::Up;
        case SDLK_DOWN: return PanelKey::Down;
        case SDLK_HOME: return PanelKey::Home;
        case SDLK_END: return PanelKey::End;
        case SDLK_PAGEUP: return PanelKey::PageUp;
        case SDLK_PAGEDOWN: return PanelKey::PageDown;
        case SDLK_TAB: return PanelKey::Tab;
        default: return std::nullopt;
    }
}

// The font size follows the display: 15 px at 96 dpi.
int font_pixels_for(SDL_Window* window) {
    float dpi = 96.0f;
    int display = SDL_GetWindowDisplayIndex(window);
    if (display >= 0) {
        SDL_GetDisplayDPI(display, &dpi, nullptr, nullptr);
    }
    return static_cast<int>(std::lround(kBaseFontPixels * std::max(96.0f, dpi) / 96.0f));
}

std::unique_ptr<FreetypeFont> load_panel_font(int pixels) {
    auto font = std::make_unique<FreetypeFont>();
    std::string error;
    if (!font->load(find_font_file("", false), find_font_file("", true), static_cast<float>(pixels), error)) {
        log_error("settings", "settings font: " + error);
        return nullptr;
    }
    return font;
}

PanelMetrics metrics_of(const FreetypeFont& font) {
    PanelMetrics metrics;
    metrics.char_width = static_cast<int>(std::lround(font.cell_width()));
    metrics.line_height = static_cast<int>(std::lround(font.cell_height()));
    return metrics;
}

void handle_event(const SDL_Event& event, SettingsPanel& panel, bool& quit) {
    if (event.type == SDL_QUIT || (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE)) {
        quit = true;
    } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
        panel.mouse_down(event.button.x, event.button.y);
    } else if (event.type == SDL_MOUSEWHEEL) {
        int x = 0;
        int y = 0;
        SDL_GetMouseState(&x, &y);
        panel.wheel(x, y, -event.wheel.y * 3);
    } else if (event.type == SDL_TEXTINPUT) {
        panel.text_input(event.text.text);
    } else if (event.type == SDL_KEYDOWN) {
        SDL_Keycode key = event.key.keysym.sym;
        bool control = (event.key.keysym.mod & KMOD_CTRL) != 0;
        if (control && key == SDLK_f) {
            panel.mouse_down(panel.layout().search.x + 1, panel.layout().search.y + 1);
        } else if (control && key == SDLK_v && SDL_HasClipboardText() == SDL_TRUE) {
            char* clip = SDL_GetClipboardText();
            panel.text_input(clip);
            SDL_free(clip);
        } else if (std::optional<PanelKey> mapped = panel_key_from(key)) {
            panel.key(*mapped);
        }
    }
}

}  // namespace

int run_sdl_settings_window(const std::filesystem::path& config_path) {
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        log_error("settings", std::string("SDL_InitSubSystem failed: ") + SDL_GetError());
        return 1;
    }
    SDL_Window* window = SDL_CreateWindow("Witty settings", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                                          kStartWidth, kStartHeight, SDL_WINDOW_RESIZABLE);
    if (window == nullptr) {
        log_error("settings", std::string("SDL_CreateWindow failed: ") + SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return 1;
    }
    std::unique_ptr<FreetypeFont> font = load_panel_font(font_pixels_for(window));
    if (font == nullptr) {
        SDL_DestroyWindow(window);
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return 1;
    }
    SettingsPanel panel(config_path);
    panel.open_conf_file = [&config_path] { open_config_in_editor(config_path); };
    panel.open_themes_folder = [&config_path] { open_folder(themes_folder_for(config_path)); };
    PixelCanvas canvas;
    SDL_StartTextInput();
    bool quit = false;
    int width = 0;
    int height = 0;
    SDL_GetWindowSize(window, &width, &height);
    panel.resize(width, height, metrics_of(*font));
    Uint64 last_tick = SDL_GetTicks64();
    while (!quit) {
        SDL_Event event;
        if (SDL_WaitEventTimeout(&event, kTickMilliseconds) != 0) {
            do {
                handle_event(event, panel, quit);
                if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                    SDL_GetWindowSize(window, &width, &height);
                    panel.resize(width, height, metrics_of(*font));
                }
            } while (SDL_PollEvent(&event) != 0);
        }
        if (SDL_GetTicks64() - last_tick >= kTickMilliseconds) {
            last_tick = SDL_GetTicks64();
            panel.tick();
        }
        if (panel.take_repaint() && !quit) {
            canvas.resize(width, height);
            panel.paint(canvas, *font);
            present_pixels(window, canvas.pixels(), width, height);
        }
    }
    SDL_DestroyWindow(window);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    return 0;
}

}  // namespace witty
