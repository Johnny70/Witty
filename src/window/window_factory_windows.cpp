// MODULE: window/window_factory_windows
// RESPONSIBILITY: create_window for Windows: a Win32Window.
// DEPENDS ON: window/window.h, window/win32_window.h
// EXPOSES: see window.h
#include "window/window.h"

#include "window/win32_window.h"

namespace witty {

std::unique_ptr<Window> create_window() { return std::make_unique<Win32Window>(); }

}  // namespace witty
