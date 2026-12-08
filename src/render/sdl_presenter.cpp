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

constexpr const char kTextureKey[] = "witty_present_texture";
constexpr const char kSurfaceKey[] = "witty_present_surface";  // set: this window is presented through its surface

// The vsync renderer of the window, created on first use; null when it cannot be had (the surface path is used then).
SDL_Renderer* vsync_renderer_of(SDL_Window* window) {
    SDL_Renderer* renderer = SDL_GetRenderer(window);
    if (renderer != nullptr) {
        return renderer;
    }
    if (SDL_GetWindowData(window, kSurfaceKey) != nullptr) {
        return nullptr;
    }
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_RendererInfo info = {};
    if (renderer != nullptr && (SDL_GetRendererInfo(renderer, &info) != 0 || (info.flags & SDL_RENDERER_PRESENTVSYNC) == 0)) {
        SDL_DestroyRenderer(renderer);  // no vsync: nothing gained over the surface
        renderer = nullptr;
    }
    if (renderer == nullptr) {
        SDL_SetWindowData(window, kSurfaceKey, window);
    }
    return renderer;
}

bool present_with_renderer(SDL_Window* window, SDL_Renderer* renderer, const std::uint32_t* pixels, int width, int height) {
    SDL_Texture* texture = static_cast<SDL_Texture*>(SDL_GetWindowData(window, kTextureKey));
    int texture_width = 0;
    int texture_height = 0;
    if (texture != nullptr) {
        SDL_QueryTexture(texture, nullptr, nullptr, &texture_width, &texture_height);
    }
    if (texture == nullptr || texture_width != width || texture_height != height) {
        if (texture != nullptr) {
            SDL_DestroyTexture(texture);
        }
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
        SDL_SetWindowData(window, kTextureKey, texture);
        if (texture == nullptr) {
            log_error("render", std::string("SDL_CreateTexture failed: ") + SDL_GetError());
            return false;
        }
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE);
    }
    if (SDL_UpdateTexture(texture, nullptr, pixels, width * kBytesPerPixel) != 0 || SDL_RenderCopy(renderer, texture, nullptr, nullptr) != 0) {
        log_error("render", std::string("presenting the texture failed: ") + SDL_GetError());
        return false;
    }
    SDL_RenderPresent(renderer);  // waits for the display refresh
    return true;
}

}  // namespace

bool presents_with_vsync(NativeWindowHandle window) {
    return SDL_GetRenderer(static_cast<SDL_Window*>(window)) != nullptr;
}

bool present_pixels(NativeWindowHandle window, const std::uint32_t* pixels, int width, int height) {
    SDL_Window* sdl_window = static_cast<SDL_Window*>(window);
    SDL_Renderer* renderer = vsync_renderer_of(sdl_window);
    if (renderer != nullptr) {
        return present_with_renderer(sdl_window, renderer, pixels, width, height);
    }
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
