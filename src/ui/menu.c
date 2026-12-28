#include "ui/menu.h"

void cb_menu_init(cb_menu *m, s32 count)
{
    m->cursor = 0;
    m->count  = count;
}

cb_menu_event cb_menu_update(cb_menu *m, const cb_menu_input *in)
{
    if (in->circle) {
        return CB_MENU_BACK;
    }
    if (in->cross) {
        return CB_MENU_SELECT;
    }
    if (in->up) {
        m->cursor = (m->cursor + m->count - 1) % m->count;
        return CB_MENU_MOVED;
    }
    if (in->down) {
        m->cursor = (m->cursor + 1) % m->count;
        return CB_MENU_MOVED;
    }
    return CB_MENU_NONE;
}
