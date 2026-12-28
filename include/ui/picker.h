#ifndef CBLOCK_UI_PICKER_H
#define CBLOCK_UI_PICKER_H

#include "core/types.h"

#define CB_PICKER_COLS  6
#define CB_PICKER_ROWS  4
#define CB_PICKER_CELLS (CB_PICKER_COLS * CB_PICKER_ROWS)
#define CB_PICKER_PAGES 2

typedef struct cb_picker {
    s32 cursor;
    s32 page;
} cb_picker;

typedef struct cb_picker_input {
    cb_bool up, down, left, right;
    cb_bool l1, r1, l2, r2;
    cb_bool cross, circle, triangle, start;
} cb_picker_input;

typedef enum cb_picker_event {
    CB_PICKER_NONE = 0,
    CB_PICKER_MOVED,
    CB_PICKER_CHOSE,
    CB_PICKER_CLOSED
} cb_picker_event;

/* L1/R1 move *active_slot as in play; L2/R2 change page. */
cb_picker_event cb_picker_update(cb_picker *p, const cb_picker_input *in,
                                 s32 *active_slot, s32 slot_count);
u8 cb_picker_block(const cb_picker *p); /* block under the cursor */
u8 cb_picker_block_at(s32 page, s32 index);

#endif /* CBLOCK_UI_PICKER_H */
