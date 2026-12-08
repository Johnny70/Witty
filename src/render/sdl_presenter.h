// MODULE: render/sdl_presenter
// RESPONSIBILITY: Show a finished pixel buffer in an SDL window, in step with the display refresh when the system allows it (SDL renderer with vsync), else by copying to the window surface.
// DEPENDS ON: window/native_window_handle.h, SDL2
// EXPOSES: present_pixels, presents_with_vsync
#pragma once

#include <cstdint>

#include "window/native_window_handle.h"

namespace witty {

// `window` is an SDL_Window*. `pixels` is width * height values 0xAARRGGBB. Returns false (and logs) on failure.
// The first call for a window picks the way: an SDL renderer with vsync (the call then returns at the next
// display refresh), or, when that cannot be created (no GPU, the dummy driver), the window surface (no waiting).
bool present_pixels(NativeWindowHandle window, const std::uint32_t* pixels, int width, int height);

// True when present_pixels waits for the display refresh for this window (after its first call).
bool presents_with_vsync(NativeWindowHandle window);

}  // namespace witty
