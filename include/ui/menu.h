#ifndef CBLOCK_UI_MENU_H
#define CBLOCK_UI_MENU_H

#include "core/types.h"

typedef struct cb_menu_input {
    cb_bool up;
    cb_bool down;
    cb_bool cross;
    cb_bool circle;
} cb_menu_input;

typedef enum cb_menu_event {
    CB_MENU_NONE = 0,
    CB_MENU_MOVED,
    CB_MENU_SELECT,
    CB_MENU_BACK
} cb_menu_event;

typedef struct cb_menu {
    s32 cursor;
    s32 count;
} cb_menu;

void cb_menu_init(cb_menu *m, s32 count);

/* Circle wins over Cross, Cross over movement. The cursor wraps. */
cb_menu_event cb_menu_update(cb_menu *m, const cb_menu_input *in);

#endif /* CBLOCK_UI_MENU_H */
