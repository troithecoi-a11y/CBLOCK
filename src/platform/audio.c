#include <string.h>
#include <SDL.h>

#include "core/log.h"
#include "platform/audio.h"
#include "platform/synth.h"

static SDL_AudioDeviceID g_dev = 0;
static cb_synth          g_synth;

static void cb_audio_callback(void *userdata, Uint8 *stream, int len_bytes)
{
    CB_UNUSED(userdata);
    cb_synth_render(&g_synth, (s16 *)stream,
                    (u32)len_bytes / (u32)sizeof(s16));
}

cb_bool cb_audio_init(void)
{
    SDL_AudioSpec want;
    SDL_AudioSpec have;

    cb_synth_reset(&g_synth);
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
    cb_log_info("Audio initialized (%d Hz)", (int)have.freq);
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
    if (g_dev == 0) {
        return;
    }
    SDL_LockAudioDevice(g_dev);
    cb_synth_play(&g_synth, id);
    SDL_UnlockAudioDevice(g_dev);
}
