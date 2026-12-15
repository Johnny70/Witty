// MODULE: render/gl_shader
// RESPONSIBILITY: Compile and link a GLSL program from two source strings.
// DEPENDS ON: render/gl_api.h
// EXPOSES: build_gl_program
#pragma once

#include <string>

#include "render/gl_api.h"

namespace witty {

// Returns the program id, or 0 with the compiler's message in `error`.
GLuint build_gl_program(const GlApi& gl, const char* vertex_source, const char* fragment_source, std::string& error);

}  // namespace witty
