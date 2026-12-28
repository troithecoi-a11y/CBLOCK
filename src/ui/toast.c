#include "ui/toast.h"

void cb_toast_show(cb_toast *t, const char *text)
{
    t->text = text;
    t->left = CB_TOAST_SECONDS;
}

void cb_toast_tick(cb_toast *t, f64 dt)
{
    if (t->left > 0.0) {
        t->left -= dt;
    }
}

cb_bool cb_toast_visible(const cb_toast *t)
{
    return (t->left > 0.0) ? CB_TRUE : CB_FALSE;
}
