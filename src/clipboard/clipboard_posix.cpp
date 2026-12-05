// MODULE: clipboard/clipboard_posix
// RESPONSIBILITY: Linux clipboard for the terminal's own copy and paste, kept in memory. Sharing the text with other
//                 programs (X11/Wayland) arrives with the SDL window, which owns the display connection.
// DEPENDS ON: clipboard/clipboard.h
// EXPOSES: see clipboard.h
#include "clipboard/clipboard.h"

#include <mutex>

namespace witty {

namespace {

// The one clipboard of this process. Copy and paste run on the UI thread; the mutex only protects tests and future threads.
std::mutex g_clipboard_mutex;
std::string g_clipboard_text;

}  // namespace

bool set_clipboard_text(NativeWindowHandle owner, const std::string& terminal_text) {
    (void)owner;  // the in-memory clipboard has no window owner
    std::lock_guard<std::mutex> lock(g_clipboard_mutex);
    g_clipboard_text = terminal_text;
    return true;
}

bool get_clipboard_text(NativeWindowHandle owner, std::string& terminal_text) {
    (void)owner;
    std::lock_guard<std::mutex> lock(g_clipboard_mutex);
    terminal_text = g_clipboard_text;
    return true;
}

}  // namespace witty
