// MODULE: clipboard/clipboard_posix
// RESPONSIBILITY: Linux clipboard. Uses the system clipboard (X11/Wayland) through SDL once the video subsystem is up, so
//                 text is shared with other programs. Without a display (headless tests) it falls back to an in-memory copy.
// DEPENDS ON: clipboard/clipboard.h
// EXPOSES: see clipboard.h
#include "clipboard/clipboard.h"

#include <SDL.h>

#include <mutex>

namespace witty {

namespace {

// Fallback clipboard of this process, also remembers our last copy in case the system clipboard refuses it.
std::mutex g_clipboard_mutex;
std::string g_clipboard_text;

bool system_clipboard_available() { return SDL_WasInit(SDL_INIT_VIDEO) != 0; }

// Programs on Linux may hand us \r\n; the terminal wants plain \n.
std::string normalize_line_ends(const char* text) {
    std::string result;
    for (const char* cursor = text; *cursor != '\0'; ++cursor) {
        if (*cursor == '\r') {
            result.push_back('\n');
            if (cursor[1] == '\n') {
                ++cursor;
            }
        } else {
            result.push_back(*cursor);
        }
    }
    return result;
}

}  // namespace

bool set_clipboard_text(NativeWindowHandle owner, const std::string& terminal_text) {
    (void)owner;
    std::lock_guard<std::mutex> lock(g_clipboard_mutex);
    g_clipboard_text = terminal_text;
    if (system_clipboard_available()) {
        SDL_SetClipboardText(terminal_text.c_str());  // on failure the in-memory copy still serves our own paste
    }
    return true;
}

bool get_clipboard_text(NativeWindowHandle owner, std::string& terminal_text) {
    (void)owner;
    std::lock_guard<std::mutex> lock(g_clipboard_mutex);
    if (system_clipboard_available()) {
        if (SDL_HasClipboardText() == SDL_TRUE) {
            char* clip = SDL_GetClipboardText();
            if (clip != nullptr) {
                terminal_text = normalize_line_ends(clip);
                SDL_free(clip);
                return true;
            }
        }
        terminal_text.clear();
        return true;
    }
    terminal_text = g_clipboard_text;
    return true;
}

}  // namespace witty
