#include <errno.h>
#include <pthread.h>

/* ALSA's headers use "inline", which strict C89 does not have */
#define inline __inline__
#include <alsa/asoundlib.h>
#undef inline

#include "core/log.h"
#include "platform/audio.h"
#include "platform/synth.h"

#define CB_AUDIO_FRAMES     512
#define CB_AUDIO_LATENCY_US 35000U

static snd_pcm_t      *g_pcm = NULL;
static pthread_t       g_thread;
static cb_bool         g_stop = CB_FALSE;
static cb_synth        g_synth;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

static cb_bool cb_audio_stopping(void)
{
    cb_bool stop;

    pthread_mutex_lock(&g_lock);
    stop = g_stop;
    pthread_mutex_unlock(&g_lock);
    return stop;
}

/* Keeps the device fed until asked to stop or the device is lost. The device
 * is opened non-blocking so that one which stops taking sound cannot stop the
 * game from quitting. */
static void *cb_audio_run(void *unused)
{
    s16 buffer[CB_AUDIO_FRAMES];
    int done;

    (void)unused;
    done = CB_AUDIO_FRAMES;
    while (!cb_audio_stopping()) {
        snd_pcm_sframes_t n;
        int ready;

        if (done >= CB_AUDIO_FRAMES) {
            pthread_mutex_lock(&g_lock);
            cb_synth_render(&g_synth, buffer, CB_AUDIO_FRAMES);
            pthread_mutex_unlock(&g_lock);
            done = 0;
        }
        ready = snd_pcm_wait(g_pcm, 100);
        if (ready == 0) {
            continue; /* no room yet */
        }
        n = (ready < 0) ? (snd_pcm_sframes_t)ready
                        : snd_pcm_writei(g_pcm, buffer + done,
                              (snd_pcm_uframes_t)(CB_AUDIO_FRAMES - done));
        if (n >= 0) {
            done += (int)n;
        } else if (n != -EAGAIN && snd_pcm_recover(g_pcm, (int)n, 1) < 0) {
            cb_log_warn("Sound stopped: %s", snd_strerror((int)n));
            break;
        }
    }
    return NULL;
}

/* ALSA's default is to start playing only once the buffer is full. The sound
 * thread waits for a whole period of room before it writes, so the last part
 * may never be filled and nothing would ever play. Start one period short. */
static int cb_audio_start_early(void)
{
    snd_pcm_sw_params_t *sw;
    snd_pcm_uframes_t buffer;
    snd_pcm_uframes_t period;
    int err;

    err = snd_pcm_get_params(g_pcm, &buffer, &period);
    if (err < 0) {
        return err;
    }
    err = snd_pcm_sw_params_malloc(&sw);
    if (err < 0) {
        return err;
    }
    err = snd_pcm_sw_params_current(g_pcm, sw);
    if (err >= 0) {
        err = snd_pcm_sw_params_set_start_threshold(g_pcm, sw,
                  (buffer > period) ? buffer - period : 1UL);
    }
    if (err >= 0) {
        err = snd_pcm_sw_params(g_pcm, sw);
    }
    snd_pcm_sw_params_free(sw);
    return err;
}

cb_bool cb_audio_init(void)
{
    int err;

    cb_synth_reset(&g_synth);
    err = snd_pcm_open(&g_pcm, "default", SND_PCM_STREAM_PLAYBACK,
                       SND_PCM_NONBLOCK);
    if (err == 0) {
        err = snd_pcm_set_params(g_pcm, SND_PCM_FORMAT_S16,
                                 SND_PCM_ACCESS_RW_INTERLEAVED, 1U,
                                 CB_AUDIO_RATE, 1, CB_AUDIO_LATENCY_US);
    }
    if (err >= 0) {
        err = cb_audio_start_early();
    }
    if (err < 0) {
        cb_log_warn("cb_audio_init: no sound (%s)", snd_strerror(err));
    } else {
        g_stop = CB_FALSE;
        if (pthread_create(&g_thread, NULL, cb_audio_run, NULL) == 0) {
            cb_log_info("Audio initialized (%d Hz)", CB_AUDIO_RATE);
            return CB_TRUE;
        }
        cb_log_warn("cb_audio_init: could not start the sound thread");
    }
    if (g_pcm) {
        snd_pcm_close(g_pcm);
        g_pcm = NULL;
    }
    return CB_FALSE;
}

void cb_audio_shutdown(void)
{
    if (!g_pcm) {
        return;
    }
    pthread_mutex_lock(&g_lock);
    g_stop = CB_TRUE;
    pthread_mutex_unlock(&g_lock);
    pthread_join(g_thread, NULL);
    snd_pcm_close(g_pcm);
    g_pcm = NULL;
}

void cb_audio_play(cb_sfx_id id)
{
    if (!g_pcm) {
        return;
    }
    pthread_mutex_lock(&g_lock);
    cb_synth_play(&g_synth, id);
    pthread_mutex_unlock(&g_lock);
}
