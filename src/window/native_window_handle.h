// MODULE: window/native_window_handle
// RESPONSIBILITY: Name the platform window handle without exposing the platform header.
// DEPENDS ON: standard library
// EXPOSES: NativeWindowHandle
#pragma once

namespace witty {

// HWND on Windows. Platform-independent code passes it on and never looks inside.
using NativeWindowHandle = void*;

}  // namespace witty
