// MODULE: window/window_class
// RESPONSIBILITY: Register the Win32 window class of the terminal window (once per process).
// DEPENDS ON: Win32
// EXPOSES: kWindowClassName, register_window_class
#pragma once

#include <windows.h>

namespace witty {

inline constexpr wchar_t kWindowClassName[] = L"WittyTerminalWindow";

// Returns true if the class exists afterwards. Does not log; the caller reports failures.
bool register_window_class(HINSTANCE instance, WNDPROC procedure);

}  // namespace witty
