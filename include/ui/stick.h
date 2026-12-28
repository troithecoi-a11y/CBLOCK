#ifndef CBLOCK_UI_STICK_H
#define CBLOCK_UI_STICK_H

#include "core/types.h"

#define CB_STICK_REPEAT_SECONDS 0.20

/* Menu steps taken from the left stick this frame. */
typedef struct cb_nav {
    cb_bool up, down, left, right;
} cb_nav;

typedef struct cb_stick_nav {
    f64 cooldown;
    cb_bool wait_centre;
} cb_stick_nav;

void cb_stick_nav_init(cb_stick_nav *s);
/* Ignore the stick until it has returned to centre. The same stick walks, so
 * it is often still pushed when a menu opens. */
void cb_stick_nav_hold(cb_stick_nav *s);
cb_nav cb_stick_nav_update(cb_stick_nav *s, f32 x, f32 y, f64 dt);

#endif /* CBLOCK_UI_STICK_H */
