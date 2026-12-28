#ifndef CBLOCK_THIRD_PARTY_CB_GL_H
#define CBLOCK_THIRD_PARTY_CB_GL_H

#include "core/types.h"

#if defined(__APPLE__)
#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION
#endif
#include <OpenGL/gl3.h>
#else
#include <GL/gl.h>
#endif

/* Initialize OpenGL function pointers (no-op on macOS OpenGL framework). */
#define cb_gl_load() (CB_TRUE)

#endif /* CBLOCK_THIRD_PARTY_CB_GL_H */
