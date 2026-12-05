// MODULE: clipboard/clipboard
// RESPONSIBILITY: Read and write Unicode text on the system clipboard.
// DEPENDS ON: window/native_window_handle.h
// EXPOSES: set_clipboard_text, get_clipboard_text
#pragma once

#include <string>

#include "window/native_window_handle.h"

namespace witty {

// `terminal_text` is UTF-8 with "\n" line ends. Returns false (and logs) on failure.
bool set_clipboard_text(NativeWindowHandle owner, const std::string& terminal_text);

// Returns false (and logs) when the clipboard cannot be opened. An empty clipboard or one
// without text returns true with empty `terminal_text`.
bool get_clipboard_text(NativeWindowHandle owner, std::string& terminal_text);

}  // namespace witty
