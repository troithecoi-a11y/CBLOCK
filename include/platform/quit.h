#ifndef CBLOCK_PLATFORM_QUIT_H
#define CBLOCK_PLATFORM_QUIT_H

#include "core/types.h"

/* Ctrl+C, a polite kill and a closed terminal ask the game to quit, so it can
 * save first. A second Ctrl+C or kill ends it at once. */
void    cb_quit_install(void);
cb_bool cb_quit_requested(void);

#endif /* CBLOCK_PLATFORM_QUIT_H */
