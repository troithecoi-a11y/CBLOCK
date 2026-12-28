#ifndef CBLOCK_PLATFORM_LINUX_PAD_H
#define CBLOCK_PLATFORM_LINUX_PAD_H

#include "core/types.h"

/* Used by the window: open a controller if there is one, read it once a frame,
 * and let it go. A controller plugged in later is found by cb_pad_poll. */
cb_bool cb_pad_open(void);
void    cb_pad_poll(cb_bool focused);
void    cb_pad_close(void);

#endif /* CBLOCK_PLATFORM_LINUX_PAD_H */
