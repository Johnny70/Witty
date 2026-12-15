// MODULE: render/gl_api
// RESPONSIBILITY: Implementation of load_gl_api.
// DEPENDS ON: render/gl_api.h, SDL2
// EXPOSES: see gl_api.h
#include "render/gl_api.h"

#include <SDL.h>

namespace witty {

bool load_gl_api(GlApi& api, std::string& error) {
#define WITTY_GL_LOAD(type, name)                                              \
    api.name = reinterpret_cast<type>(SDL_GL_GetProcAddress(#name));           \
    if (api.name == nullptr) {                                                 \
        error = std::string("OpenGL function missing: ") + #name;              \
        return false;                                                          \
    }
    WITTY_GL_FUNCTIONS(WITTY_GL_LOAD)
#undef WITTY_GL_LOAD
    return true;
}

}  // namespace witty
