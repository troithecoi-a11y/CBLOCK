#ifndef CBLOCK_GFX_VIEW_H
#define CBLOCK_GFX_VIEW_H

#include "core/types.h"

/* View settings that need no graphics context, so they can be tested. */

typedef enum cb_retro_mode {
    CB_RETRO_OFF    = 0,
    CB_RETRO_LIGHT  = 1,
    CB_RETRO_MEDIUM = 2,
    CB_RETRO_HEAVY  = 3,
    CB_RETRO_COUNT  = 4
} cb_retro_mode;

typedef struct cb_retro_params {
    s32 low_w;    /* offscreen size; 0 draws straight to the window */
    s32 low_h;
    f32 jitter_x; /* vertex snap grid; 0 = no wobble */
    f32 jitter_y;
    f32 warp;     /* affine texture warping strength */
    f32 levels;   /* colour levels for dithering; 0 = off */
    f32 spread;
} cb_retro_params;

cb_retro_mode cb_retro_next(cb_retro_mode mode);
const char   *cb_retro_name(cb_retro_mode mode);
void          cb_retro_params_for(cb_retro_mode mode, s32 win_w, s32 win_h,
                                  cb_retro_params *out);

/* Extra canvas units on each side of the centred cw x ch UI canvas. */
void cb_ui_margins(s32 win_w, s32 win_h, s32 cw, s32 ch,
                   f32 *out_mx, f32 *out_my);

/* Fills order with 0..n-1, largest dist_sq first. */
void cb_order_far_to_near(const f32 *dist_sq, u32 n, u32 *order);

#endif /* CBLOCK_GFX_VIEW_H */
