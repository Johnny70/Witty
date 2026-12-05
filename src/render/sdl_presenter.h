// MODULE: render/sdl_presenter
// RESPONSIBILITY: Copy a finished pixel buffer to the surface of an SDL window.
// DEPENDS ON: window/native_window_handle.h, SDL2
// EXPOSES: present_pixels
#pragma once

#include <cstdint>

#include "window/native_window_handle.h"

namespace witty {

// `window` is an SDL_Window*. `pixels` is width * height values 0xAARRGGBB. Returns false (and logs) on failure.
bool present_pixels(NativeWindowHandle window, const std::uint32_t* pixels, int width, int height);

}  // namespace witty
