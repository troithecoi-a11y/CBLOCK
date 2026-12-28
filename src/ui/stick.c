#include "ui/stick.h"

#define CB_STICK_THRESHOLD 0.55f

void cb_stick_nav_init(cb_stick_nav *s)
{
    s->cooldown    = 0.0;
    s->wait_centre = CB_FALSE;
}

void cb_stick_nav_hold(cb_stick_nav *s)
{
    s->wait_centre = CB_TRUE;
}

cb_nav cb_stick_nav_update(cb_stick_nav *s, f32 x, f32 y, f64 dt)
{
    cb_nav n;

    n.up = n.down = n.left = n.right = CB_FALSE;
    if (s->cooldown > 0.0) {
        s->cooldown -= dt;
    }
    if (x >= -CB_STICK_THRESHOLD && x <= CB_STICK_THRESHOLD &&
        y >= -CB_STICK_THRESHOLD && y <= CB_STICK_THRESHOLD) {
        s->wait_centre = CB_FALSE;
        return n;
    }
    if (s->wait_centre || s->cooldown > 0.0) {
        return n;
    }
    if (y < -CB_STICK_THRESHOLD) {
        n.up = CB_TRUE;
    } else if (y > CB_STICK_THRESHOLD) {
        n.down = CB_TRUE;
    } else if (x < 0.0f) {
        n.left = CB_TRUE;
    } else {
        n.right = CB_TRUE;
    }
    s->cooldown = CB_STICK_REPEAT_SECONDS;
    return n;
}
