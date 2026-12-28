#include "gfx/view.h"

cb_retro_mode cb_retro_next(cb_retro_mode mode)
{
    return (cb_retro_mode)(((int)mode + 1) % (int)CB_RETRO_COUNT);
}

const char *cb_retro_name(cb_retro_mode mode)
{
    switch (mode) {
        case CB_RETRO_LIGHT:  return "LIGHT";
        case CB_RETRO_MEDIUM: return "MEDIUM";
        case CB_RETRO_HEAVY:  return "HEAVY";
        default:              return "OFF";
    }
}

void cb_retro_params_for(cb_retro_mode mode, s32 win_w, s32 win_h,
                         cb_retro_params *out)
{
    f32 base_x;
    f32 base_y;

    out->low_w = 0;
    out->low_h = 0;
    out->jitter_x = 0.0f;
    out->jitter_y = 0.0f;
    out->warp = 0.0f;
    out->levels = 0.0f;
    out->spread = 0.0f;
    if (win_w <= 0 || win_h <= 0) {
        return;
    }
    if (mode == CB_RETRO_LIGHT) {
        out->low_h = 270;
        base_x = 320.0f; base_y = 200.0f;
        out->warp = 1.0f; out->levels = 20.0f; out->spread = 0.95f;
    } else if (mode == CB_RETRO_MEDIUM) {
        out->low_h = 240;
        base_x = 240.0f; base_y = 150.0f;
        out->warp = 1.6f; out->levels = 12.0f; out->spread = 1.15f;
    } else if (mode == CB_RETRO_HEAVY) {
        out->low_h = 192;
        base_x = 160.0f; base_y = 100.0f;
        out->warp = 2.5f; out->levels = 6.0f; out->spread = 1.35f;
    } else {
        return;
    }
    out->low_w = (out->low_h * win_w) / win_h;
    if (out->low_w < 1) {
        out->low_w = 1;
    }
    /* The base grid was tuned for 4:3; keep the same step size when wider */
    out->jitter_x = base_x * ((f32)win_w * 3.0f) / ((f32)win_h * 4.0f);
    out->jitter_y = base_y;
}

void cb_ui_margins(s32 win_w, s32 win_h, s32 cw, s32 ch,
                   f32 *out_mx, f32 *out_my)
{
    f32 sx;
    f32 sy;
    f32 scale;

    *out_mx = 0.0f;
    *out_my = 0.0f;
    if (win_w <= 0 || win_h <= 0 || cw <= 0 || ch <= 0) {
        return;
    }
    sx    = (f32)win_w / (f32)cw;
    sy    = (f32)win_h / (f32)ch;
    scale = (sx < sy) ? sx : sy;
    *out_mx = ((f32)win_w / scale - (f32)cw) * 0.5f;
    *out_my = ((f32)win_h / scale - (f32)ch) * 0.5f;
}

void cb_order_far_to_near(const f32 *dist_sq, u32 n, u32 *order)
{
    u32 i;

    for (i = 0U; i < n; ++i) {
        u32 j;

        j = i;
        while (j > 0U && dist_sq[order[j - 1U]] < dist_sq[i]) {
            order[j] = order[j - 1U];
            --j;
        }
        order[j] = i;
    }
}
