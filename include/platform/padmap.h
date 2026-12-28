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

/* How one controller model numbers its controls on macOS: HID button usages,
 * and generic desktop usages for the sticks. */
typedef struct cb_mac_pad_model {
    u32         vendor;
    u32         product;
    const char *name;
    u8          button[CB_PAD_COUNT];
    u8          lx;
    u8          ly;
    u8          rx;
    u8          ry;
} cb_mac_pad_model;

/* NULL for a controller that has not been recorded. */
const cb_mac_pad_model *cb_padmap_mac_model(u32 vendor, u32 product);
/* One HID value from that controller. */
void    cb_padmap_mac(cb_pad_state *s, const cb_mac_pad_model *m,
                      u32 page, u32 usage, s32 value, s32 min, s32 max);

/* Hand the state to the input module. */
void    cb_padmap_apply(const cb_pad_state *s);
/* The same, but while the window lacks focus everything reads as let go, and
 * what is held when focus returns does not count until pressed again. */
void    cb_padmap_deliver(const cb_pad_state *s, cb_bool focused);

#endif /* CBLOCK_PLATFORM_PADMAP_H */
