#ifndef CBLOCK_CORE_EXIT_CODE_H
#define CBLOCK_CORE_EXIT_CODE_H

/* What the program ends with. 1 is left to checking tools, and 126 and up to
 * the shell, which reports a crash as 128 plus the signal number. */
#define CB_EXIT_OK             0
#define CB_EXIT_NO_DISPLAY    10
#define CB_EXIT_NO_OPENGL     11
#define CB_EXIT_MISSING_FILES 20
#define CB_EXIT_BAD_GRAPHICS  21
#define CB_EXIT_NO_MEMORY     30
#define CB_EXIT_SAVE_FAILED   40

/* One line saying what a code means and what to try. */
const char *cb_exit_text(int code);
/* The first of the paths that cannot be opened, or NULL if all can. */
const char *cb_first_missing_file(const char *const *paths, int count);

#endif /* CBLOCK_CORE_EXIT_CODE_H */
