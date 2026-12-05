# tests/window

**Responsibility:** Tests for `src/window`, one `<module>_test.cpp` per module.

**Contents:** Test executables registered in the root `CMakeLists.txt`.

**Allowed dependencies:** `src/window` (and what it already depends on) and `tests/check.h`.

**Linux (phase 3):** `control_keys_test` (portable), `sdl_window_test` (Linux only: SDL dummy video driver; pushed key, text, mouse, wheel, resize and wake events reach the handlers; the renderer presents into the window).
