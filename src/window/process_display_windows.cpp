// MODULE: window/process_display_windows
// RESPONSIBILITY: Process-wide display services of Windows: per-monitor DPI and the window-less error box.
// DEPENDS ON: window/window.h, text/text_encoding.h, log/log.h, Win32
// EXPOSES: see window.h (enable_per_monitor_dpi, show_error_box)
#include <windows.h>

#include "log/log.h"
#include "text/text_encoding.h"
#include "window/window.h"

namespace witty {

void enable_per_monitor_dpi() {
    if (!SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)) {
        log_error("window", "per-monitor dpi awareness failed, win32 error " + std::to_string(GetLastError()));
    }
}

void show_error_box(const std::string& title, const std::string& text) {
    MessageBoxW(nullptr, utf16_from_utf8(text).c_str(), utf16_from_utf8(title).c_str(), MB_OK | MB_ICONERROR);
}

}  // namespace witty
