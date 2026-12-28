#ifndef CBLOCK_UI_TOAST_H
#define CBLOCK_UI_TOAST_H

#include "core/types.h"

#define CB_TOAST_SECONDS 2.0

/* A short message shown over the current screen. */
typedef struct cb_toast {
    const char *text; /* must outlive the toast */
    f64 left;
} cb_toast;

void    cb_toast_show(cb_toast *t, const char *text);
void    cb_toast_tick(cb_toast *t, f64 dt);
cb_bool cb_toast_visible(const cb_toast *t);

#endif /* CBLOCK_UI_TOAST_H */
