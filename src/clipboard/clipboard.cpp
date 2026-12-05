// MODULE: clipboard/clipboard
// RESPONSIBILITY: Implementation of the Win32 clipboard access.
// DEPENDS ON: clipboard/clipboard.h
// EXPOSES: see clipboard.h
#include "clipboard/clipboard.h"

#include <windows.h>

#include <cstring>

#include "clipboard/clipboard_text.h"
#include "log/log.h"

namespace witty {

namespace {

constexpr int kOpenAttempts = 10;
constexpr DWORD kOpenRetryDelayMilliseconds = 10;

// Another program may hold the clipboard briefly, so retry a few times.
bool open_clipboard_with_retry(HWND owner) {
    for (int attempt = 0; attempt < kOpenAttempts; ++attempt) {
        if (OpenClipboard(owner)) {
            return true;
        }
        Sleep(kOpenRetryDelayMilliseconds);
    }
    log_error("clipboard", "OpenClipboard failed (win32 error " +
                               std::to_string(GetLastError()) + ")");
    return false;
}

}  // namespace

bool set_clipboard_text(NativeWindowHandle owner, const std::string& terminal_text) {
    std::wstring wide = to_clipboard_format(terminal_text);
    if (wide.empty() && !terminal_text.empty()) {
        log_error("clipboard", "text is not valid UTF-8, nothing copied");
        return false;
    }
    if (!open_clipboard_with_retry(static_cast<HWND>(owner))) {
        return false;
    }
    size_t bytes = (wide.size() + 1) * sizeof(wchar_t);
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (memory == nullptr) {
        CloseClipboard();
        log_error("clipboard", "GlobalAlloc failed");
        return false;
    }
    void* destination = GlobalLock(memory);
    std::memcpy(destination, wide.c_str(), bytes);
    GlobalUnlock(memory);
    EmptyClipboard();
    if (SetClipboardData(CF_UNICODETEXT, memory) == nullptr) {
        GlobalFree(memory);
        CloseClipboard();
        log_error("clipboard", "SetClipboardData failed (win32 error " +
                                   std::to_string(GetLastError()) + ")");
        return false;
    }
    CloseClipboard();
    return true;
}

bool get_clipboard_text(NativeWindowHandle owner, std::string& terminal_text) {
    terminal_text.clear();
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT)) {
        return true;
    }
    if (!open_clipboard_with_retry(static_cast<HWND>(owner))) {
        return false;
    }
    HANDLE data = GetClipboardData(CF_UNICODETEXT);
    if (data != nullptr) {
        const wchar_t* text = static_cast<const wchar_t*>(GlobalLock(data));
        if (text != nullptr) {
            terminal_text = from_clipboard_format(text);
            GlobalUnlock(data);
        }
    }
    CloseClipboard();
    return true;
}

}  // namespace witty
