#include "cb_gl.h"

#include <GL/glx.h>

#include "core/log.h"

#define CB_GL_DEFINE(type, name) type cb_##name = NULL;
CB_GL_FUNCTIONS(CB_GL_DEFINE)
#undef CB_GL_DEFINE

cb_bool cb_gl_load(void)
{
    cb_bool ok;

    ok = CB_TRUE;
#define CB_GL_GET(type, name)                                              \
    cb_##name = (type)glXGetProcAddressARB((const GLubyte *)#name);        \
    if (!cb_##name) {                                                      \
        cb_log_error("OpenGL function %s is missing", #name);              \
        ok = CB_FALSE;                                                     \
    }
    CB_GL_FUNCTIONS(CB_GL_GET)
#undef CB_GL_GET
    return ok;
}
