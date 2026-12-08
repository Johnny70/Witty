// MODULE: window/sdl_popup_menu
// RESPONSIBILITY: Implementation of the Linux right-click menu.
// DEPENDS ON: window/sdl_popup_menu.h, settings_ui/panel_canvas.h, render/freetype_font.h, render/font_locator_posix.h, render/sdl_presenter.h, log/log.h
// EXPOSES: see sdl_popup_menu.h
#include "window/sdl_popup_menu.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include "log/log.h"
#include "render/font_locator_posix.h"
#include "render/freetype_font.h"
#include "render/sdl_presenter.h"
#include "settings_ui/panel_canvas.h"

namespace witty {

namespace {

constexpr int kFontPixels = 15;
constexpr Rgb kBackground = {250, 250, 250};
constexpr Rgb kBorder = {140, 140, 140};
constexpr Rgb kText = {20, 20, 20};
constexpr Rgb kDim = {105, 105, 105};
constexpr Rgb kAccent = {0, 120, 215};
constexpr Rgb kOnAccent = {255, 255, 255};

struct MenuGeometry {
    int row_height = 0;
    int separator_height = 0;
    int pad = 0;
    int width = 0;
    int height = 0;
    std::vector<int> tops;  // y of each entry
};

MenuGeometry measure(const std::vector<PopupMenuEntry>& entries, const PanelCanvas& canvas) {
    MenuGeometry geometry;
    geometry.row_height = canvas.line_height() * 3 / 2;
    geometry.separator_height = canvas.line_height() / 2;
    geometry.pad = canvas.char_width() * 2;
    int widest = 0;
    int y = 3;
    for (const PopupMenuEntry& entry : entries) {
        widest = std::max(widest, canvas.text_width(entry.label) + (entry.shortcut.empty() ? 0 : 4 * canvas.char_width() + canvas.text_width(entry.shortcut)));
        geometry.tops.push_back(y);
        y += entry.is_separator ? geometry.separator_height : geometry.row_height;
    }
    geometry.width = widest + 2 * geometry.pad;
    geometry.height = y + 3;
    return geometry;
}

int entry_at(const std::vector<PopupMenuEntry>& entries, const MenuGeometry& geometry, int x, int y) {
    if (x < 0 || x >= geometry.width) {
        return -1;
    }
    for (size_t index = 0; index < entries.size(); ++index) {
        int height = entries[index].is_separator ? geometry.separator_height : geometry.row_height;
        if (!entries[index].is_separator && y >= geometry.tops[index] && y < geometry.tops[index] + height) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

void paint_menu(PixelCanvas& pixels, FreetypeFont& font, const std::vector<PopupMenuEntry>& entries,
                const MenuGeometry& geometry, int hovered) {
    PanelCanvas canvas(pixels, font);
    canvas.fill(0, 0, geometry.width, geometry.height, kBackground);
    canvas.frame(0, 0, geometry.width, geometry.height, kBorder);
    for (size_t index = 0; index < entries.size(); ++index) {
        const PopupMenuEntry& entry = entries[index];
        int top = geometry.tops[index];
        if (entry.is_separator) {
            canvas.fill(geometry.pad / 2, top + geometry.separator_height / 2, geometry.width - geometry.pad, 1, kBorder);
            continue;
        }
        bool active = static_cast<int>(index) == hovered;
        if (active) {
            canvas.fill(2, top, geometry.width - 4, geometry.row_height, kAccent);
        }
        int text_y = top + (geometry.row_height - canvas.line_height()) / 2;
        canvas.text(geometry.pad, text_y, entry.label, active ? kOnAccent : kText);
        canvas.text(geometry.width - geometry.pad - canvas.text_width(entry.shortcut), text_y, entry.shortcut,
                    active ? kOnAccent : kDim);
    }
}

// Where the menu opens on the desktop, kept inside the display that holds the click.
void place_inside_display(int& x, int& y, const MenuGeometry& geometry) {
    SDL_Rect bounds = {0, 0, 0, 0};
    SDL_Point point = {x, y};
    int display = SDL_GetPointDisplayIndex(&point);
    if (display >= 0 && SDL_GetDisplayBounds(display, &bounds) == 0) {
        x = std::max(bounds.x, std::min(x, bounds.x + bounds.w - geometry.width));
        y = std::max(bounds.y, std::min(y, bounds.y + bounds.h - geometry.height));
    }
}

}  // namespace

std::vector<PopupMenuEntry> popup_menu_entries() {
    return {
        {"Copy", "Ctrl+Shift+C", false, Command::Copy},
        {"Paste", "Ctrl+Shift+V", false, Command::Paste},
        {"Find", "Ctrl+Shift+F", false, Command::Search},
        {"", "", true, Command::Copy},
        {"New tab", "Ctrl+Shift+T", false, Command::NewTab},
        {"Split right", "Ctrl+Shift+D", false, Command::SplitRight},
        {"Split down", "Ctrl+Shift+E", false, Command::SplitDown},
        {"", "", true, Command::Copy},
        {"Welcome screen", "Ctrl+Shift+F1", false, Command::ShowWelcome},
        {"Settings", "Ctrl+Shift+S", false, Command::OpenSettings},
    };
}

std::optional<Command> choose_popup_command(SDL_Window* owner, int client_x, int client_y) {
    float dpi = 96.0f;
    int owner_display = SDL_GetWindowDisplayIndex(owner);
    if (owner_display >= 0) {
        SDL_GetDisplayDPI(owner_display, &dpi, nullptr, nullptr);
    }
    FreetypeFont font;
    std::string error;
    int pixels = static_cast<int>(std::lround(kFontPixels * std::max(96.0f, dpi) / 96.0f));
    if (!font.load(find_font_file("", false), "", static_cast<float>(pixels), error)) {
        log_error("popup_menu", "menu font: " + error);
        return std::nullopt;
    }
    std::vector<PopupMenuEntry> entries = popup_menu_entries();
    PixelCanvas canvas;
    MenuGeometry geometry = measure(entries, PanelCanvas(canvas, font));
    int owner_x = 0;
    int owner_y = 0;
    SDL_GetWindowPosition(owner, &owner_x, &owner_y);
    // Open where the pointer is (it is still where the click was); the window position is only the fallback.
    int x = 0;
    int y = 0;
    SDL_GetGlobalMouseState(&x, &y);
    if (x == 0 && y == 0) {
        x = owner_x + client_x;
        y = owner_y + client_y;
    }
    place_inside_display(x, y, geometry);
    SDL_Window* window = SDL_CreateWindow("", x, y, geometry.width, geometry.height,
                                          SDL_WINDOW_BORDERLESS | SDL_WINDOW_ALWAYS_ON_TOP | SDL_WINDOW_SKIP_TASKBAR |
                                              SDL_WINDOW_POPUP_MENU);  // not managed by the window manager: it opens exactly at the pointer
    if (window == nullptr) {
        log_error("popup_menu", std::string("SDL_CreateWindow failed: ") + SDL_GetError());
        return std::nullopt;
    }
    SDL_PumpEvents();
    SDL_SetWindowPosition(window, x, y);  // some window managers ignore the position given at creation
    SDL_RaiseWindow(window);
    std::optional<Command> chosen;
    int hovered = -1;
    bool done = false;
    Uint32 menu_id = SDL_GetWindowID(window);
    bool dirty = true;
    while (!done) {
        SDL_Event event;
        if (SDL_WaitEventTimeout(&event, 100) != 0) {
            do {
                if (event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)) {
                    done = true;
                } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.windowID != menu_id) {
                    done = true;  // a click anywhere else closes the menu
                } else if (event.type == SDL_MOUSEMOTION && event.motion.windowID == menu_id) {
                    int now = entry_at(entries, geometry, event.motion.x, event.motion.y);
                    dirty = dirty || now != hovered;
                    hovered = now;
                } else if (event.type == SDL_KEYDOWN && (event.key.keysym.sym == SDLK_DOWN || event.key.keysym.sym == SDLK_UP)) {
                    int step = event.key.keysym.sym == SDLK_DOWN ? 1 : -1;
                    int count = static_cast<int>(entries.size());
                    int next = hovered;
                    do {
                        next = (next + step + count) % count;
                    } while (entries[static_cast<size_t>(next)].is_separator);
                    hovered = next;
                    dirty = true;
                } else if (event.type == SDL_KEYDOWN && (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) && hovered >= 0) {
                    chosen = entries[static_cast<size_t>(hovered)].command;
                    done = true;
                } else if (event.type == SDL_MOUSEBUTTONDOWN) {
                    int index = entry_at(entries, geometry, event.button.x, event.button.y);
                    if (index >= 0) {
                        chosen = entries[static_cast<size_t>(index)].command;
                        done = true;
                    }
                } else if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_EXPOSED) {
                    dirty = true;
                }
            } while (!done && SDL_PollEvent(&event) != 0);
        }
        if (dirty && !done) {
            dirty = false;
            canvas.resize(geometry.width, geometry.height);
            paint_menu(canvas, font, entries, geometry, hovered);
            present_pixels(window, canvas.pixels(), geometry.width, geometry.height);
        }
    }
    SDL_DestroyWindow(window);
    SDL_RaiseWindow(owner);
    return chosen;
}

}  // namespace witty
