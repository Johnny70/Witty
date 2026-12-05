// MODULE: window/sdl_key_map
// RESPONSIBILITY: Map SDL key codes to the platform-independent virtual key codes of window/virtual_keys.h.
// DEPENDS ON: window/virtual_keys.h, SDL2
// EXPOSES: virtual_key_from_sdl
#pragma once

#include <SDL.h>

namespace witty {

// Letters give the upper-case ASCII code, digits their ASCII code. Returns 0 for keys without a mapping.
unsigned virtual_key_from_sdl(SDL_Keycode key);

}  // namespace witty
