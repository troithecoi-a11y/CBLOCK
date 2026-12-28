#include "platform/padmap.h"

/* Linux input event types and codes, named here so this builds anywhere */
#define CB_EV_KEY 1U
#define CB_EV_ABS 3U

#define CB_BTN_SOUTH  0x130U
#define CB_BTN_EAST   0x131U
#define CB_BTN_X      0x133U /* xpad: the left face button */
#define CB_BTN_Y      0x134U /* xpad: the top face button */
#define CB_BTN_TL     0x136U
#define CB_BTN_TR     0x137U
#define CB_BTN_SELECT 0x13AU
#define CB_BTN_START  0x13BU

#define CB_ABS_X     0x00U
#define CB_ABS_Y     0x01U
#define CB_ABS_Z     0x02U
#define CB_ABS_RX    0x03U
#define CB_ABS_RY    0x04U
#define CB_ABS_RZ    0x05U
#define CB_ABS_HAT0X 0x10U
#define CB_ABS_HAT0Y 0x11U

f32 cb_padmap_stick(s32 value, s32 min, s32 max)
{
    f32 v;

    if (max <= min) {
        return 0.0f;
    }
    v = 2.0f * ((f32)value - (f32)min) / ((f32)max - (f32)min) - 1.0f;
    if (v > -CB_PAD_DEADZONE && v < CB_PAD_DEADZONE) {
        return 0.0f;
    }
    if (v > 1.0f) {
        return 1.0f;
    }
    return (v < -1.0f) ? -1.0f : v;
}

cb_bool cb_padmap_trigger(s32 value, s32 min, s32 max)
{
    if (max <= min) {
        return CB_FALSE;
    }
    return (((f32)value - (f32)min) / ((f32)max - (f32)min) > CB_PAD_THRESHOLD)
               ? CB_TRUE : CB_FALSE;
}

static void cb_padmap_hat(cb_pad_state *s, cb_pad_button low,
                          cb_pad_button high, s32 value)
{
    s->button[low]  = (value < 0) ? CB_TRUE : CB_FALSE;
    s->button[high] = (value > 0) ? CB_TRUE : CB_FALSE;
}

static void cb_padmap_xpad_key(cb_pad_state *s, u32 code, cb_bool down)
{
    cb_pad_button btn;

    switch (code) {
        case CB_BTN_SOUTH:  btn = CB_PAD_CROSS;    break;
        case CB_BTN_EAST:   btn = CB_PAD_CIRCLE;   break;
        case CB_BTN_X:      btn = CB_PAD_SQUARE;   break;
        case CB_BTN_Y:      btn = CB_PAD_TRIANGLE; break;
        case CB_BTN_TL:     btn = CB_PAD_L1;       break;
        case CB_BTN_TR:     btn = CB_PAD_R1;       break;
        case CB_BTN_SELECT: btn = CB_PAD_SELECT;   break;
        case CB_BTN_START:  btn = CB_PAD_START;    break;
        default:            return;
    }
    s->button[btn] = down;
}

void cb_padmap_xpad(cb_pad_state *s, u32 type, u32 code, s32 value,
                    s32 min, s32 max)
{
    if (type == CB_EV_KEY) {
        cb_padmap_xpad_key(s, code, value ? CB_TRUE : CB_FALSE);
        return;
    }
    if (type != CB_EV_ABS) {
        return;
    }
    switch (code) {
        case CB_ABS_X:  s->lx = cb_padmap_stick(value, min, max); break;
        case CB_ABS_Y:  s->ly = cb_padmap_stick(value, min, max); break;
        case CB_ABS_RX: s->rx = cb_padmap_stick(value, min, max); break;
        case CB_ABS_RY: s->ry = cb_padmap_stick(value, min, max); break;
        case CB_ABS_Z:
            s->button[CB_PAD_L2] = cb_padmap_trigger(value, min, max);
            break;
        case CB_ABS_RZ:
            s->button[CB_PAD_R2] = cb_padmap_trigger(value, min, max);
            break;
        case CB_ABS_HAT0X:
            cb_padmap_hat(s, CB_PAD_LEFT, CB_PAD_RIGHT, value);
            break;
        case CB_ABS_HAT0Y:
            cb_padmap_hat(s, CB_PAD_UP, CB_PAD_DOWN, value);
            break;
        default:
            break;
    }
}

cb_bool cb_padmap_is_gamepad(const u8 *key_bits, size_t len)
{
    if (!key_bits || len <= CB_BTN_SOUTH / 8U) {
        return CB_FALSE;
    }
    return (key_bits[CB_BTN_SOUTH / 8U] & (1U << (CB_BTN_SOUTH % 8U)))
               ? CB_TRUE : CB_FALSE;
}

#define CB_HID_PAGE_DESKTOP 1U
#define CB_HID_PAGE_BUTTON  9U

static const cb_mac_pad_model g_mac_models[] = {
    /* Sony's PlayStation 3 pad and knockoffs that report as one. Usages in
     * cb_pad_button order. */
    { 0x054CU, 0x0268U, "PS3 Controller",
      { 15, 14, 13, 16, 11, 12, 9, 10, 5, 7, 8, 6, 4, 1 },
      48, 49, 50, 53 }
};

const cb_mac_pad_model *cb_padmap_mac_model(u32 vendor, u32 product)
{
    size_t i;

    for (i = 0U; i < sizeof(g_mac_models) / sizeof(g_mac_models[0]); ++i) {
        if (g_mac_models[i].vendor == vendor &&
            g_mac_models[i].product == product) {
            return &g_mac_models[i];
        }
    }
    return NULL;
}

void cb_padmap_mac(cb_pad_state *s, const cb_mac_pad_model *m,
                   u32 page, u32 usage, s32 value, s32 min, s32 max)
{
    int i;

    if (page == CB_HID_PAGE_BUTTON) {
        for (i = 0; i < CB_PAD_COUNT; ++i) {
            if (m->button[i] == usage) {
                s->button[i] = value ? CB_TRUE : CB_FALSE;
            }
        }
    } else if (page == CB_HID_PAGE_DESKTOP) {
        if (usage == m->lx) {
            s->lx = cb_padmap_stick(value, min, max);
        } else if (usage == m->ly) {
            s->ly = cb_padmap_stick(value, min, max);
        } else if (usage == m->rx) {
            s->rx = cb_padmap_stick(value, min, max);
        } else if (usage == m->ry) {
            s->ry = cb_padmap_stick(value, min, max);
        }
    }
}

void cb_padmap_apply(const cb_pad_state *s)
{
    int i;

    for (i = 0; i < CB_PAD_COUNT; ++i) {
        cb_input_set_pad_button((cb_pad_button)i, s->button[i]);
    }
    cb_input_set_pad_sticks(s->lx, s->ly, s->rx, s->ry);
}

void cb_padmap_deliver(const cb_pad_state *s, cb_bool focused)
{
    static const cb_pad_state nothing; /* all zero */
    static cb_bool was_focused = CB_TRUE;

    if (!focused) {
        cb_padmap_apply(&nothing);
    } else {
        cb_padmap_apply(s);
        if (!was_focused) {
            cb_input_pad_consume_held();
        }
    }
    was_focused = focused;
}
