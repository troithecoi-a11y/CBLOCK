#include <math.h>
#include <string.h>

#include "platform/synth.h"

#define CB_TWO_PI 6.28318530717958647692

static f32 cb_audio_rand_signed(u32 *state)
{
    u32 x;

    x = *state;
    if (x == 0U) {
        x = 0x19985150U;
    }
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return ((f32)(x & 0xFFFFU) / 32767.5f) - 1.0f;
}

void cb_synth_reset(cb_synth *s)
{
    memset(s->voices, 0, sizeof(s->voices));
    s->seed = 19981998U;
}

void cb_synth_render(cb_synth *synth, s16 *out, u32 frames)
{
    int i;
    int v;

    for (i = 0; i < (int)frames; ++i) {
        f32 mix;

        mix = 0.0f;
        for (v = 0; v < CB_AUDIO_MAX_VOICES; ++v) {
            cb_voice *vc;
            f32 t;
            f32 env;
            f32 cur_freq;
            f32 tone;
            f32 noise;
            f32 smp;

            vc = &synth->voices[v];
            if (!vc->active) {
                continue;
            }

            t = (vc->len > 0U) ? ((f32)vc->pos / (f32)vc->len) : 1.0f;

            /* Fast attack, crisp exponential-ish decay */
            if (t < 0.06f) {
                env = t / 0.06f;
            } else {
                f32 rem;

                rem = 1.0f - ((t - 0.06f) / 0.94f);
                env = rem * rem;
            }

            /* Two-step pitch jump for menu confirm/cancel/memory card chimes */
            if (vc->id == CB_SFX_MENU_SELECT ||
                vc->id == CB_SFX_MENU_BACK ||
                vc->id == CB_SFX_MEMCARD) {
                cur_freq = (t < 0.45f) ? vc->freq : vc->freq_end;
            } else {
                cur_freq = vc->freq + (vc->freq_end - vc->freq) * t;
            }

            vc->phase += cur_freq / (f32)CB_AUDIO_RATE;
            if (vc->phase >= 1.0f) {
                vc->phase -= 1.0f;
            }

            tone  = (f32)sin((double)vc->phase * CB_TWO_PI);
            noise = cb_audio_rand_signed(&vc->rng);

            smp = tone * (1.0f - vc->noise_mix) + noise * vc->noise_mix;

            /* 1-pole low-pass filter to soften the noise */
            vc->lp_state += vc->lp_alpha * (smp - vc->lp_state);
            mix += vc->lp_state * env * vc->gain;

            vc->pos += 1U;
            if (vc->pos >= vc->len) {
                vc->active = CB_FALSE;
            }
        }

        /* Clamp mix */
        if (mix > 0.95f) {
            mix = 0.95f;
        } else if (mix < -0.95f) {
            mix = -0.95f;
        }

        out[i] = (s16)(mix * 28000.0f);
    }
}

void cb_synth_play(cb_synth *s, cb_sfx_id id)
{
    int slot;
    int i;
    f32 jitter;
    cb_voice *vc;

    if (id <= CB_SFX_NONE || id >= CB_SFX_COUNT) {
        return;
    }

    /* Find free voice or steal oldest active voice */
    slot = 0;
    for (i = 0; i < CB_AUDIO_MAX_VOICES; ++i) {
        if (!s->voices[i].active) {
            slot = i;
            break;
        }
        if (s->voices[i].pos > s->voices[slot].pos) {
            slot = i;
        }
    }

    jitter = 1.0f + cb_audio_rand_signed(&s->seed) * 0.08f;
    vc     = &s->voices[slot];
    memset(vc, 0, sizeof(cb_voice));
    vc->active   = CB_TRUE;
    vc->id       = id;
    vc->rng      = s->seed ^ ((u32)slot * 2654435761U);
    vc->lp_state = 0.0f;

    switch (id) {
        case CB_SFX_BREAK:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.14f);
            vc->freq      = 175.0f * jitter;
            vc->freq_end  = 62.0f  * jitter;
            vc->noise_mix = 0.72f;
            vc->gain      = 0.58f;
            vc->lp_alpha  = 0.19f;
            break;
        case CB_SFX_PLACE:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.08f);
            vc->freq      = 240.0f * jitter;
            vc->freq_end  = 110.0f * jitter;
            vc->noise_mix = 0.45f;
            vc->gain      = 0.50f;
            vc->lp_alpha  = 0.24f;
            break;
        case CB_SFX_STEP:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.065f);
            vc->freq      = 120.0f * jitter;
            vc->freq_end  = 58.0f  * jitter;
            vc->noise_mix = 0.65f;
            vc->gain      = 0.24f;
            vc->lp_alpha  = 0.12f;
            break;
        case CB_SFX_JUMP:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.11f);
            vc->freq      = 160.0f * jitter;
            vc->freq_end  = 340.0f * jitter;
            vc->noise_mix = 0.20f;
            vc->gain      = 0.34f;
            vc->lp_alpha  = 0.21f;
            break;
        case CB_SFX_SPLASH:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.20f);
            vc->freq      = 190.0f * jitter;
            vc->freq_end  = 90.0f  * jitter;
            vc->noise_mix = 0.90f;
            vc->gain      = 0.42f;
            vc->lp_alpha  = 0.14f;
            break;
        case CB_SFX_MENU_MOVE:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.045f);
            vc->freq      = 640.0f;
            vc->freq_end  = 640.0f;
            vc->noise_mix = 0.05f;
            vc->gain      = 0.28f;
            vc->lp_alpha  = 0.33f;
            break;
        case CB_SFX_MENU_SELECT:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.12f);
            vc->freq      = 520.0f;
            vc->freq_end  = 780.0f;
            vc->noise_mix = 0.04f;
            vc->gain      = 0.34f;
            vc->lp_alpha  = 0.33f;
            break;
        case CB_SFX_MENU_BACK:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.11f);
            vc->freq      = 440.0f;
            vc->freq_end  = 280.0f;
            vc->noise_mix = 0.06f;
            vc->gain      = 0.32f;
            vc->lp_alpha  = 0.28f;
            break;
        case CB_SFX_MEMCARD:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.18f);
            vc->freq      = 360.0f;
            vc->freq_end  = 720.0f;
            vc->noise_mix = 0.12f;
            vc->gain      = 0.35f;
            vc->lp_alpha  = 0.29f;
            break;
        default:
            vc->active = CB_FALSE;
            break;
    }
}
