#ifndef CBLOCK_THIRD_PARTY_CB_GL_H
#define CBLOCK_THIRD_PARTY_CB_GL_H

#include "core/types.h"

#if defined(__APPLE__)
#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION
#endif
#include <OpenGL/gl3.h>

/* The macOS framework exports every function, so there is nothing to load. */
#define cb_gl_load() (CB_TRUE)
#else
#include <GL/gl.h>
#include <GL/glext.h>

/* libGL only promises the oldest functions by name. Every newer one the game
 * calls is listed here, loaded by cb_gl_load and reached through a pointer. */
#define CB_GL_FUNCTIONS(X) \
    X(PFNGLACTIVETEXTUREPROC, glActiveTexture) \
    X(PFNGLATTACHSHADERPROC, glAttachShader) \
    X(PFNGLBINDBUFFERPROC, glBindBuffer) \
    X(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer) \
    X(PFNGLBINDRENDERBUFFERPROC, glBindRenderbuffer) \
    X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray) \
    X(PFNGLBLITFRAMEBUFFERPROC, glBlitFramebuffer) \
    X(PFNGLBUFFERDATAPROC, glBufferData) \
    X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus) \
    X(PFNGLCOMPILESHADERPROC, glCompileShader) \
    X(PFNGLCREATEPROGRAMPROC, glCreateProgram) \
    X(PFNGLCREATESHADERPROC, glCreateShader) \
    X(PFNGLDELETEBUFFERSPROC, glDeleteBuffers) \
    X(PFNGLDELETEFRAMEBUFFERSPROC, glDeleteFramebuffers) \
    X(PFNGLDELETEPROGRAMPROC, glDeleteProgram) \
    X(PFNGLDELETERENDERBUFFERSPROC, glDeleteRenderbuffers) \
    X(PFNGLDELETESHADERPROC, glDeleteShader) \
    X(PFNGLDELETEVERTEXARRAYSPROC, glDeleteVertexArrays) \
    X(PFNGLDETACHSHADERPROC, glDetachShader) \
    X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) \
    X(PFNGLFRAMEBUFFERRENDERBUFFERPROC, glFramebufferRenderbuffer) \
    X(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D) \
    X(PFNGLGENBUFFERSPROC, glGenBuffers) \
    X(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers) \
    X(PFNGLGENRENDERBUFFERSPROC, glGenRenderbuffers) \
    X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays) \
    X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog) \
    X(PFNGLGETPROGRAMIVPROC, glGetProgramiv) \
    X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog) \
    X(PFNGLGETSHADERIVPROC, glGetShaderiv) \
    X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) \
    X(PFNGLLINKPROGRAMPROC, glLinkProgram) \
    X(PFNGLRENDERBUFFERSTORAGEPROC, glRenderbufferStorage) \
    X(PFNGLSHADERSOURCEPROC, glShaderSource) \
    X(PFNGLUNIFORM1FPROC, glUniform1f) \
    X(PFNGLUNIFORM1IPROC, glUniform1i) \
    X(PFNGLUNIFORM2FPROC, glUniform2f) \
    X(PFNGLUNIFORM3FPROC, glUniform3f) \
    X(PFNGLUNIFORMMATRIX4FVPROC, glUniformMatrix4fv) \
    X(PFNGLUSEPROGRAMPROC, glUseProgram) \
    X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer)

#define CB_GL_DECLARE(type, name) extern type cb_##name;
CB_GL_FUNCTIONS(CB_GL_DECLARE)
#undef CB_GL_DECLARE

#define glActiveTexture cb_glActiveTexture
#define glAttachShader cb_glAttachShader
#define glBindBuffer cb_glBindBuffer
#define glBindFramebuffer cb_glBindFramebuffer
#define glBindRenderbuffer cb_glBindRenderbuffer
#define glBindVertexArray cb_glBindVertexArray
#define glBlitFramebuffer cb_glBlitFramebuffer
#define glBufferData cb_glBufferData
#define glCheckFramebufferStatus cb_glCheckFramebufferStatus
#define glCompileShader cb_glCompileShader
#define glCreateProgram cb_glCreateProgram
#define glCreateShader cb_glCreateShader
#define glDeleteBuffers cb_glDeleteBuffers
#define glDeleteFramebuffers cb_glDeleteFramebuffers
#define glDeleteProgram cb_glDeleteProgram
#define glDeleteRenderbuffers cb_glDeleteRenderbuffers
#define glDeleteShader cb_glDeleteShader
#define glDeleteVertexArrays cb_glDeleteVertexArrays
#define glDetachShader cb_glDetachShader
#define glEnableVertexAttribArray cb_glEnableVertexAttribArray
#define glFramebufferRenderbuffer cb_glFramebufferRenderbuffer
#define glFramebufferTexture2D cb_glFramebufferTexture2D
#define glGenBuffers cb_glGenBuffers
#define glGenFramebuffers cb_glGenFramebuffers
#define glGenRenderbuffers cb_glGenRenderbuffers
#define glGenVertexArrays cb_glGenVertexArrays
#define glGetProgramInfoLog cb_glGetProgramInfoLog
#define glGetProgramiv cb_glGetProgramiv
#define glGetShaderInfoLog cb_glGetShaderInfoLog
#define glGetShaderiv cb_glGetShaderiv
#define glGetUniformLocation cb_glGetUniformLocation
#define glLinkProgram cb_glLinkProgram
#define glRenderbufferStorage cb_glRenderbufferStorage
#define glShaderSource cb_glShaderSource
#define glUniform1f cb_glUniform1f
#define glUniform1i cb_glUniform1i
#define glUniform2f cb_glUniform2f
#define glUniform3f cb_glUniform3f
#define glUniformMatrix4fv cb_glUniformMatrix4fv
#define glUseProgram cb_glUseProgram
#define glVertexAttribPointer cb_glVertexAttribPointer

/* False, with the name logged, if any function is missing. */
cb_bool cb_gl_load(void);
#endif

#endif /* CBLOCK_THIRD_PARTY_CB_GL_H */
