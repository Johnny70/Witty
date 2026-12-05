// MODULE: render/sdl_presenter
// RESPONSIBILITY: Implementation of present_pixels.
// DEPENDS ON: render/sdl_presenter.h, log/log.h
// EXPOSES: see sdl_presenter.h
#include "render/sdl_presenter.h"

#include <SDL.h>

#include <string>

#include "log/log.h"

namespace witty {

namespace {

constexpr int kBitsPerPixel = 32;
constexpr int kBytesPerPixel = 4;

}  // namespace

bool present_pixels(NativeWindowHandle window, const std::uint32_t* pixels, int width, int height) {
    SDL_Window* sdl_window = static_cast<SDL_Window*>(window);
    SDL_Surface* target = SDL_GetWindowSurface(sdl_window);
    if (target == nullptr) {
        log_error("render", std::string("SDL_GetWindowSurface failed: ") + SDL_GetError());
        return false;
    }
    // The pixel buffer is shared with the surface for the blit only; it is never written through it.
    SDL_Surface* source = SDL_CreateRGBSurfaceFrom(const_cast<std::uint32_t*>(pixels), width, height, kBitsPerPixel,
                                                   width * kBytesPerPixel, 0x00FF0000, 0x0000FF00, 0x000000FF, 0);
    if (source == nullptr) {
        log_error("render", std::string("SDL_CreateRGBSurfaceFrom failed: ") + SDL_GetError());
        return false;
    }
    int blit_result = SDL_BlitSurface(source, nullptr, target, nullptr);
    SDL_FreeSurface(source);
    if (blit_result != 0) {
        log_error("render", std::string("SDL_BlitSurface failed: ") + SDL_GetError());
        return false;
    }
    if (SDL_UpdateWindowSurface(sdl_window) != 0) {
        log_error("render", std::string("SDL_UpdateWindowSurface failed: ") + SDL_GetError());
        return false;
    }
    return true;
}

}  // namespace witty
