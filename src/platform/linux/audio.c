#include <pthread.h>

#include <alsa/asoundlib.h>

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

/* Keeps the device fed until asked to stop or the device is lost. */
static void *cb_audio_run(void *unused)
{
    s16 buffer[CB_AUDIO_FRAMES];

    (void)unused;
    for (;;) {
        cb_bool stop;
        snd_pcm_sframes_t n;

        pthread_mutex_lock(&g_lock);
        stop = g_stop;
        cb_synth_render(&g_synth, buffer, CB_AUDIO_FRAMES);
        pthread_mutex_unlock(&g_lock);
        if (stop) {
            break;
        }
        n = snd_pcm_writei(g_pcm, buffer, CB_AUDIO_FRAMES);
        if (n < 0 && snd_pcm_recover(g_pcm, (int)n, 1) < 0) {
            cb_log_warn("Sound stopped: %s", snd_strerror((int)n));
            break;
        }
    }
    return NULL;
}

cb_bool cb_audio_init(void)
{
    int err;

    cb_synth_reset(&g_synth);
    err = snd_pcm_open(&g_pcm, "default", SND_PCM_STREAM_PLAYBACK, 0);
    if (err == 0) {
        err = snd_pcm_set_params(g_pcm, SND_PCM_FORMAT_S16,
                                 SND_PCM_ACCESS_RW_INTERLEAVED, 1U,
                                 CB_AUDIO_RATE, 1, CB_AUDIO_LATENCY_US);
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
