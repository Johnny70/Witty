// MODULE: render/gl_shader
// RESPONSIBILITY: Implementation of build_gl_program.
// DEPENDS ON: render/gl_shader.h
// EXPOSES: see gl_shader.h
#include "render/gl_shader.h"

#include <vector>

namespace witty {

namespace {

GLuint compile(const GlApi& gl, GLenum kind, const char* source, std::string& error) {
    GLuint shader = gl.glCreateShader(kind);
    gl.glShaderSource(shader, 1, &source, nullptr);
    gl.glCompileShader(shader);
    GLint ok = 0;
    gl.glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok == GL_TRUE) {
        return shader;
    }
    GLint length = 0;
    gl.glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    std::vector<char> log(static_cast<std::size_t>(length > 1 ? length : 1), '\0');
    gl.glGetShaderInfoLog(shader, length, nullptr, log.data());
    error = std::string(kind == GL_VERTEX_SHADER ? "vertex shader: " : "fragment shader: ") + log.data();
    gl.glDeleteShader(shader);
    return 0;
}

}  // namespace

GLuint build_gl_program(const GlApi& gl, const char* vertex_source, const char* fragment_source, std::string& error) {
    GLuint vertex = compile(gl, GL_VERTEX_SHADER, vertex_source, error);
    if (vertex == 0) {
        return 0;
    }
    GLuint fragment = compile(gl, GL_FRAGMENT_SHADER, fragment_source, error);
    if (fragment == 0) {
        gl.glDeleteShader(vertex);
        return 0;
    }
    GLuint program = gl.glCreateProgram();
    gl.glAttachShader(program, vertex);
    gl.glAttachShader(program, fragment);
    gl.glLinkProgram(program);
    gl.glDeleteShader(vertex);
    gl.glDeleteShader(fragment);
    GLint ok = 0;
    gl.glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (ok == GL_TRUE) {
        return program;
    }
    GLint length = 0;
    gl.glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    std::vector<char> log(static_cast<std::size_t>(length > 1 ? length : 1), '\0');
    gl.glGetProgramInfoLog(program, length, nullptr, log.data());
    error = std::string("link: ") + log.data();
    gl.glDeleteProgram(program);
    return 0;
}

}  // namespace witty
