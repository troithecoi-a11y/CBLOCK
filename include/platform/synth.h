#ifndef CBLOCK_PLATFORM_SYNTH_H
#define CBLOCK_PLATFORM_SYNTH_H

#include "core/types.h"
#include "platform/audio.h"

/* Sound effects made in code and mixed to mono 16-bit. No operating system
 * calls: each audio backend feeds its device from cb_synth_render, and guards
 * the synth against being played and rendered at once. */

#define CB_AUDIO_RATE       44100
#define CB_AUDIO_MAX_VOICES 8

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

typedef struct cb_synth {
    cb_voice voices[CB_AUDIO_MAX_VOICES];
    u32      seed;
} cb_synth;

void cb_synth_reset(cb_synth *s);
void cb_synth_play(cb_synth *s, cb_sfx_id id);
void cb_synth_render(cb_synth *s, s16 *out, u32 frames);

#endif /* CBLOCK_PLATFORM_SYNTH_H */
