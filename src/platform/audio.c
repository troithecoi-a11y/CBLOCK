#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <SDL.h>

#include "core/log.h"
#include "platform/audio.h"

#define CB_AUDIO_RATE       22050
#define CB_AUDIO_MAX_VOICES 8
#define CB_AUDIO_HOLD_STEPS 3     /* ~7.35 kHz sample-and-hold lo-fi crunch */
#define CB_AUDIO_QUANT_BITS 64.0f /* ~6-7 bit gritty 1998 DAC quantization  */

typedef struct cb_voice {
    cb_bool   active;
    cb_sfx_id id;
    u32       pos;
    u32       len;
    f32       phase;
    f32       freq;
    f32       freq_end;
    f32       noise_mix;
    f32       gain;
    f32       lp_state;
    f32       lp_alpha;
    u32       rng;
} cb_voice;

static SDL_AudioDeviceID g_dev = 0;
static cb_voice          g_voices[CB_AUDIO_MAX_VOICES];
static u32               g_seed = 19981998U;
static f32               g_hold_sample = 0.0f;
static u32               g_hold_count  = 0U;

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

static void cb_audio_callback(void *userdata, Uint8 *stream, int len_bytes)
{
    Sint16 *out;
    int samples;
    int i;
    int v;

    CB_UNUSED(userdata);

    out     = (Sint16 *)stream;
    samples = len_bytes / (int)sizeof(Sint16);

    for (i = 0; i < samples; ++i) {
        f32 mix;

        mix = 0.0f;
        for (v = 0; v < CB_AUDIO_MAX_VOICES; ++v) {
            cb_voice *vc;
            f32 t;
            f32 env;
            f32 cur_freq;
            f32 tone;
            f32 noise;
            f32 s;

            vc = &g_voices[v];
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

            /* Two-step pitch jump for PS1 menu confirm/cancel/memcard chimes */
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

            /* Gritty PS1 square/triangle hybrid oscillator */
            tone  = (vc->phase < 0.5f) ? 0.85f : -0.85f;
            noise = cb_audio_rand_signed(&vc->rng);

            s = tone * (1.0f - vc->noise_mix) + noise * vc->noise_mix;

            /* 1-pole low-pass filter to warm up harsh aliasing */
            vc->lp_state += vc->lp_alpha * (s - vc->lp_state);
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

        /* Real-time PS1 SPU sample-and-hold decimation + low-bit DAC quantization */
        if (g_hold_count == 0U) {
            g_hold_sample = (f32)floor((double)(mix * CB_AUDIO_QUANT_BITS + 0.5f)) / CB_AUDIO_QUANT_BITS;
        }
        g_hold_count += 1U;
        if (g_hold_count >= CB_AUDIO_HOLD_STEPS) {
            g_hold_count = 0U;
        }

        out[i] = (Sint16)(g_hold_sample * 28000.0f);
    }
}

cb_bool cb_audio_init(void)
{
    SDL_AudioSpec want;
    SDL_AudioSpec have;

    memset(g_voices, 0, sizeof(g_voices));
    g_hold_sample = 0.0f;
    g_hold_count  = 0U;

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        cb_log_warn("cb_audio_init: SDL audio unavailable (%s)", SDL_GetError());
        return CB_FALSE;
    }

    memset(&want, 0, sizeof(want));
    want.freq     = CB_AUDIO_RATE;
    want.format   = AUDIO_S16SYS;
    want.channels = 1;
    want.samples  = 512;
    want.callback = cb_audio_callback;

    g_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (g_dev == 0) {
        cb_log_warn("cb_audio_init: SDL_OpenAudioDevice failed (%s)", SDL_GetError());
        return CB_FALSE;
    }

    SDL_PauseAudioDevice(g_dev, 0);
    cb_log_info("PS1 bit-crunched audio initialized (%d Hz, %d-step crush)",
                (int)have.freq, (int)CB_AUDIO_HOLD_STEPS);
    return CB_TRUE;
}

void cb_audio_shutdown(void)
{
    if (g_dev != 0) {
        SDL_CloseAudioDevice(g_dev);
        g_dev = 0;
    }
}

void cb_audio_play(cb_sfx_id id)
{
    int slot;
    int i;
    f32 jitter;
    cb_voice *vc;

    if (g_dev == 0 || id <= CB_SFX_NONE || id >= CB_SFX_COUNT) {
        return;
    }

    SDL_LockAudioDevice(g_dev);

    /* Find free voice or steal oldest active voice */
    slot = 0;
    for (i = 0; i < CB_AUDIO_MAX_VOICES; ++i) {
        if (!g_voices[i].active) {
            slot = i;
            break;
        }
        if (g_voices[i].pos > g_voices[slot].pos) {
            slot = i;
        }
    }

    jitter = 1.0f + cb_audio_rand_signed(&g_seed) * 0.08f;
    vc     = &g_voices[slot];
    memset(vc, 0, sizeof(cb_voice));
    vc->active   = CB_TRUE;
    vc->id       = id;
    vc->rng      = g_seed ^ ((u32)slot * 2654435761U);
    vc->lp_state = 0.0f;

    switch (id) {
        case CB_SFX_BREAK:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.14f);
            vc->freq      = 175.0f * jitter;
            vc->freq_end  = 62.0f  * jitter;
            vc->noise_mix = 0.72f;
            vc->gain      = 0.58f;
            vc->lp_alpha  = 0.34f;
            break;
        case CB_SFX_PLACE:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.08f);
            vc->freq      = 240.0f * jitter;
            vc->freq_end  = 110.0f * jitter;
            vc->noise_mix = 0.45f;
            vc->gain      = 0.50f;
            vc->lp_alpha  = 0.42f;
            break;
        case CB_SFX_STEP:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.065f);
            vc->freq      = 120.0f * jitter;
            vc->freq_end  = 58.0f  * jitter;
            vc->noise_mix = 0.65f;
            vc->gain      = 0.24f;
            vc->lp_alpha  = 0.22f;
            break;
        case CB_SFX_JUMP:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.11f);
            vc->freq      = 160.0f * jitter;
            vc->freq_end  = 340.0f * jitter;
            vc->noise_mix = 0.20f;
            vc->gain      = 0.34f;
            vc->lp_alpha  = 0.38f;
            break;
        case CB_SFX_SPLASH:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.20f);
            vc->freq      = 190.0f * jitter;
            vc->freq_end  = 90.0f  * jitter;
            vc->noise_mix = 0.90f;
            vc->gain      = 0.42f;
            vc->lp_alpha  = 0.26f;
            break;
        case CB_SFX_MENU_MOVE:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.045f);
            vc->freq      = 640.0f;
            vc->freq_end  = 640.0f;
            vc->noise_mix = 0.05f;
            vc->gain      = 0.28f;
            vc->lp_alpha  = 0.55f;
            break;
        case CB_SFX_MENU_SELECT:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.12f);
            vc->freq      = 520.0f;
            vc->freq_end  = 780.0f;
            vc->noise_mix = 0.04f;
            vc->gain      = 0.34f;
            vc->lp_alpha  = 0.55f;
            break;
        case CB_SFX_MENU_BACK:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.11f);
            vc->freq      = 440.0f;
            vc->freq_end  = 280.0f;
            vc->noise_mix = 0.06f;
            vc->gain      = 0.32f;
            vc->lp_alpha  = 0.48f;
            break;
        case CB_SFX_MEMCARD:
            vc->len       = (u32)(CB_AUDIO_RATE * 0.18f);
            vc->freq      = 360.0f;
            vc->freq_end  = 720.0f;
            vc->noise_mix = 0.12f;
            vc->gain      = 0.35f;
            vc->lp_alpha  = 0.50f;
            break;
        default:
            vc->active = CB_FALSE;
            break;
    }

    SDL_UnlockAudioDevice(g_dev);
}
