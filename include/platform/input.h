#ifndef CBLOCK_PLATFORM_INPUT_H
#define CBLOCK_PLATFORM_INPUT_H

#include "core/types.h"

typedef enum cb_pad_button {
    CB_PAD_CROSS = 0,
    CB_PAD_CIRCLE,
    CB_PAD_TRIANGLE,
    CB_PAD_SQUARE,
    CB_PAD_L1,
    CB_PAD_R1,
    CB_PAD_L2,
    CB_PAD_R2,
    CB_PAD_UP,
    CB_PAD_DOWN,
    CB_PAD_LEFT,
    CB_PAD_RIGHT,
    CB_PAD_START,
    CB_PAD_SELECT,
    CB_PAD_COUNT
} cb_pad_button;

void    cb_input_init(void);
void    cb_input_begin_frame(void);

cb_bool cb_input_pad_connected(void);
cb_bool cb_input_pad_down(cb_pad_button btn);
cb_bool cb_input_pad_pressed(cb_pad_button btn);
void    cb_input_pad_left_stick(f32 *out_x, f32 *out_y);
void    cb_input_pad_right_stick(f32 *out_x, f32 *out_y);

/* Buttons down now read as up until they have been released once. */
void    cb_input_pad_consume_held(void);

/* Platform backend state updaters */
void    cb_input_set_pad_connected(cb_bool connected);
void    cb_input_set_pad_button(cb_pad_button btn, cb_bool down);
void    cb_input_set_pad_sticks(f32 lx, f32 ly, f32 rx, f32 ry);

#endif /* CBLOCK_PLATFORM_INPUT_H */
