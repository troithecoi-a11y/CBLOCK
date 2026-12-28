#include <string.h>
#include "platform/input.h"

static u8      g_pad_curr[CB_PAD_COUNT];
static u8      g_pad_prev[CB_PAD_COUNT];
static u8      g_pad_held[CB_PAD_COUNT]; /* consumed until released */
static cb_bool g_pad_connected = CB_FALSE;
static f32     g_pad_lx        = 0.0f;
static f32     g_pad_ly        = 0.0f;
static f32     g_pad_rx        = 0.0f;
static f32     g_pad_ry        = 0.0f;

void cb_input_init(void)
{
    memset(g_pad_curr,   0, sizeof(g_pad_curr));
    memset(g_pad_prev,   0, sizeof(g_pad_prev));
    memset(g_pad_held,   0, sizeof(g_pad_held));
    g_pad_connected = CB_FALSE;
    g_pad_lx        = 0.0f;
    g_pad_ly        = 0.0f;
    g_pad_rx        = 0.0f;
    g_pad_ry        = 0.0f;
}

void cb_input_begin_frame(void)
{
    memcpy(g_pad_prev,   g_pad_curr,   sizeof(g_pad_curr));
}

void cb_input_pad_consume_held(void)
{
    memcpy(g_pad_held, g_pad_curr, sizeof(g_pad_held));
}

cb_bool cb_input_pad_connected(void)
{
    return g_pad_connected;
}

cb_bool cb_input_pad_down(cb_pad_button btn)
{
    if (btn < 0 || btn >= CB_PAD_COUNT) {
        return CB_FALSE;
    }
    return (g_pad_curr[btn] && !g_pad_held[btn]) ? CB_TRUE : CB_FALSE;
}

cb_bool cb_input_pad_pressed(cb_pad_button btn)
{
    if (btn < 0 || btn >= CB_PAD_COUNT) {
        return CB_FALSE;
    }
    return (g_pad_curr[btn] && !g_pad_prev[btn] && !g_pad_held[btn]) ? CB_TRUE : CB_FALSE;
}

void cb_input_pad_left_stick(f32 *out_x, f32 *out_y)
{
    if (out_x) {
        *out_x = g_pad_lx;
    }
    if (out_y) {
        *out_y = g_pad_ly;
    }
}

void cb_input_pad_right_stick(f32 *out_x, f32 *out_y)
{
    if (out_x) {
        *out_x = g_pad_rx;
    }
    if (out_y) {
        *out_y = g_pad_ry;
    }
}

void cb_input_set_pad_connected(cb_bool connected)
{
    g_pad_connected = connected;
    if (!connected) {
        memset(g_pad_curr, 0, sizeof(g_pad_curr));
        memset(g_pad_held, 0, sizeof(g_pad_held));
        g_pad_lx = 0.0f;
        g_pad_ly = 0.0f;
        g_pad_rx = 0.0f;
        g_pad_ry = 0.0f;
    }
}

void cb_input_set_pad_button(cb_pad_button btn, cb_bool down)
{
    if (btn < 0 || btn >= CB_PAD_COUNT) {
        return;
    }
    g_pad_curr[btn] = down ? 1U : 0U;
    if (!down) {
        g_pad_held[btn] = 0U;
    }
}

void cb_input_set_pad_sticks(f32 lx, f32 ly, f32 rx, f32 ry)
{
    g_pad_lx = lx;
    g_pad_ly = ly;
    g_pad_rx = rx;
    g_pad_ry = ry;
}
