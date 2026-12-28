#ifndef CBLOCK_PLATFORM_PADMAP_H
#define CBLOCK_PLATFORM_PADMAP_H

#include "core/types.h"
#include "platform/input.h"

/* Turns raw controller events into CBLOCK buttons and sticks. No operating
 * system calls, so every system's mapping is tested everywhere. */

#define CB_PAD_DEADZONE  0.18f
#define CB_PAD_THRESHOLD 0.35f

typedef struct cb_pad_state {
    cb_bool button[CB_PAD_COUNT];
    f32     lx;
    f32     ly;
    f32     rx;
    f32     ry;
} cb_pad_state;

/* An axis reading to -1..1, with the dead zone applied. */
f32     cb_padmap_stick(s32 value, s32 min, s32 max);
/* A trigger reading to pressed or not. */
cb_bool cb_padmap_trigger(s32 value, s32 min, s32 max);

/* One Linux input event from a controller driven by xpad. */
void    cb_padmap_xpad(cb_pad_state *s, u32 type, u32 code, s32 value,
                       s32 min, s32 max);
/* Whether a Linux device's key bitmap is that of a gamepad. */
cb_bool cb_padmap_is_gamepad(const u8 *key_bits, size_t len);

/* Hand the state to the input module. */
void    cb_padmap_apply(const cb_pad_state *s);

#endif /* CBLOCK_PLATFORM_PADMAP_H */
