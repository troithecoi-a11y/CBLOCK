#include <stdio.h>

#include "core/exit_code.h"

const char *cb_exit_text(int code)
{
    switch (code) {
        case CB_EXIT_OK:
            return "finished normally";
        case CB_EXIT_NO_DISPLAY:
            return "no window: check that a desktop session is running";
        case CB_EXIT_NO_OPENGL:
            return "no OpenGL 3.3: check the graphics driver";
        case CB_EXIT_MISSING_FILES:
            return "game files missing: run from the CBLOCK folder, "
                   "or install it again";
        case CB_EXIT_BAD_GRAPHICS:
            return "a shader or picture would not load: see the lines above";
        case CB_EXIT_NO_MEMORY:
            return "out of memory";
        case CB_EXIT_SAVE_FAILED:
            return "the world could not be saved: check disk space and "
                   "folder permissions";
        default:
            return "unknown exit code";
    }
}

const char *cb_first_missing_file(const char *const *paths, int count)
{
    int i;

    for (i = 0; i < count; ++i) {
        FILE *fp = fopen(paths[i], "rb");

        if (!fp) {
            return paths[i];
        }
        fclose(fp);
    }
    return NULL;
}
