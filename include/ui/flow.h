#ifndef CBLOCK_UI_FLOW_H
#define CBLOCK_UI_FLOW_H

#include "core/types.h"

typedef enum cb_ui_screen {
    CB_UI_TITLE = 0,
    CB_UI_PAUSE,
    CB_UI_CONTROLS,
    CB_UI_MEMORY_CARD,
    CB_UI_SETTINGS,
    CB_UI_PLAYING
} cb_ui_screen;

typedef struct cb_ui_flow {
    cb_ui_screen screen;
    cb_ui_screen return_to; /* where Circle leads from a sub-screen */
} cb_ui_flow;

/* Show a sub-screen, remembering the current one. */
void cb_ui_open(cb_ui_flow *f, cb_ui_screen next);
void cb_ui_back(cb_ui_flow *f, cb_bool world_loaded);
/* The Start button: PLAYING <-> PAUSE only. */
void cb_ui_start(cb_ui_flow *f);
/* Call every frame: without a controller PLAYING becomes PAUSE. Returns
 * whether it just did. Plugging one back in does not resume. */
cb_bool cb_ui_pad_check(cb_ui_flow *f, cb_bool connected);

#endif /* CBLOCK_UI_FLOW_H */
