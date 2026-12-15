// MODULE: render/gl_api
// RESPONSIBILITY: The OpenGL 3.3 core functions Witty uses, loaded through SDL_GL_GetProcAddress (no link-time dependency on libGL).
// DEPENDS ON: SDL2, GL/glcorearb.h
// EXPOSES: GlApi, load_gl_api
#pragma once

#include <GL/glcorearb.h>

#include <string>

namespace witty {

#define WITTY_GL_FUNCTIONS(X)                                \
    X(PFNGLACTIVETEXTUREPROC, glActiveTexture)               \
    X(PFNGLATTACHSHADERPROC, glAttachShader)                 \
    X(PFNGLBINDBUFFERPROC, glBindBuffer)                     \
    X(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer)           \
    X(PFNGLBINDTEXTUREPROC, glBindTexture)                   \
    X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray)           \
    X(PFNGLBLENDFUNCPROC, glBlendFunc)                       \
    X(PFNGLBLENDFUNCSEPARATEPROC, glBlendFuncSeparate)       \
    X(PFNGLBLITFRAMEBUFFERPROC, glBlitFramebuffer)           \
    X(PFNGLBUFFERDATAPROC, glBufferData)                     \
    X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus) \
    X(PFNGLCLEARPROC, glClear)                               \
    X(PFNGLCLEARCOLORPROC, glClearColor)                     \
    X(PFNGLCOMPILESHADERPROC, glCompileShader)               \
    X(PFNGLCREATEPROGRAMPROC, glCreateProgram)               \
    X(PFNGLCREATESHADERPROC, glCreateShader)                 \
    X(PFNGLDELETEBUFFERSPROC, glDeleteBuffers)               \
    X(PFNGLDELETEFRAMEBUFFERSPROC, glDeleteFramebuffers)     \
    X(PFNGLDELETEPROGRAMPROC, glDeleteProgram)               \
    X(PFNGLDELETESHADERPROC, glDeleteShader)                 \
    X(PFNGLDELETETEXTURESPROC, glDeleteTextures)             \
    X(PFNGLDELETEVERTEXARRAYSPROC, glDeleteVertexArrays)     \
    X(PFNGLDISABLEPROC, glDisable)                           \
    X(PFNGLDRAWARRAYSPROC, glDrawArrays)                     \
    X(PFNGLDRAWELEMENTSPROC, glDrawElements)                 \
    X(PFNGLENABLEPROC, glEnable)                             \
    X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) \
    X(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D) \
    X(PFNGLGENBUFFERSPROC, glGenBuffers)                     \
    X(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers)           \
    X(PFNGLGENTEXTURESPROC, glGenTextures)                   \
    X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays)           \
    X(PFNGLGETERRORPROC, glGetError)                         \
    X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog)       \
    X(PFNGLGETPROGRAMIVPROC, glGetProgramiv)                 \
    X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog)         \
    X(PFNGLGETSHADERIVPROC, glGetShaderiv)                   \
    X(PFNGLGETSTRINGPROC, glGetString)                       \
    X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation)     \
    X(PFNGLLINKPROGRAMPROC, glLinkProgram)                   \
    X(PFNGLPIXELSTOREIPROC, glPixelStorei)                   \
    X(PFNGLREADBUFFERPROC, glReadBuffer)                     \
    X(PFNGLREADPIXELSPROC, glReadPixels)                     \
    X(PFNGLSCISSORPROC, glScissor)                           \
    X(PFNGLSHADERSOURCEPROC, glShaderSource)                 \
    X(PFNGLTEXIMAGE2DPROC, glTexImage2D)                     \
    X(PFNGLTEXPARAMETERIPROC, glTexParameteri)               \
    X(PFNGLTEXSUBIMAGE2DPROC, glTexSubImage2D)               \
    X(PFNGLUNIFORM1FPROC, glUniform1f)                       \
    X(PFNGLUNIFORM1IPROC, glUniform1i)                       \
    X(PFNGLUNIFORM2FPROC, glUniform2f)                       \
    X(PFNGLUNIFORM2IPROC, glUniform2i)                       \
    X(PFNGLUNIFORM3FPROC, glUniform3f)                       \
    X(PFNGLUNIFORM4FPROC, glUniform4f)                       \
    X(PFNGLUSEPROGRAMPROC, glUseProgram)                     \
    X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer)   \
    X(PFNGLVIEWPORTPROC, glViewport)

struct GlApi {
#define WITTY_GL_MEMBER(type, name) type name = nullptr;
    WITTY_GL_FUNCTIONS(WITTY_GL_MEMBER)
#undef WITTY_GL_MEMBER
};

// Fills `api` from the current GL context. Returns false and names the first missing function in `error`.
bool load_gl_api(GlApi& api, std::string& error);

}  // namespace witty
