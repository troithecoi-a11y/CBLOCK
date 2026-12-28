#include <pthread.h>
#include <string.h>

#include <AudioToolbox/AudioQueue.h>

#include "core/log.h"
#include "platform/audio.h"
#include "platform/synth.h"

#define CB_AUDIO_BUFFERS 3
#define CB_AUDIO_FRAMES  512

static AudioQueueRef   g_queue = NULL;
static cb_synth        g_synth;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

/* Called on the queue's own thread each time it finishes a buffer. */
static void cb_audio_fill(void *user, AudioQueueRef queue,
                          AudioQueueBufferRef buffer)
{
    (void)user;
    pthread_mutex_lock(&g_lock);
    cb_synth_render(&g_synth, (s16 *)buffer->mAudioData, CB_AUDIO_FRAMES);
    pthread_mutex_unlock(&g_lock);
    buffer->mAudioDataByteSize = CB_AUDIO_FRAMES * (UInt32)sizeof(s16);
    AudioQueueEnqueueBuffer(queue, buffer, 0, NULL);
}

cb_bool cb_audio_init(void)
{
    AudioStreamBasicDescription format;
    OSStatus status;
    int i;

    cb_synth_reset(&g_synth);

    memset(&format, 0, sizeof(format));
    format.mSampleRate       = CB_AUDIO_RATE;
    format.mFormatID         = kAudioFormatLinearPCM;
    format.mFormatFlags      = kLinearPCMFormatFlagIsSignedInteger |
                               kLinearPCMFormatFlagIsPacked;
    format.mBytesPerPacket   = sizeof(s16);
    format.mFramesPerPacket  = 1;
    format.mBytesPerFrame    = sizeof(s16);
    format.mChannelsPerFrame = 1;
    format.mBitsPerChannel   = 16;

    status = AudioQueueNewOutput(&format, cb_audio_fill, NULL, NULL, NULL, 0,
                                 &g_queue);
    for (i = 0; status == 0 && i < CB_AUDIO_BUFFERS; ++i) {
        AudioQueueBufferRef buffer;

        status = AudioQueueAllocateBuffer(
            g_queue, CB_AUDIO_FRAMES * (UInt32)sizeof(s16), &buffer);
        if (status == 0) {
            cb_audio_fill(NULL, g_queue, buffer);
        }
    }
    if (status == 0) {
        status = AudioQueueStart(g_queue, NULL);
    }
    if (status != 0) {
        cb_log_warn("cb_audio_init: no sound (error %d)", (int)status);
        cb_audio_shutdown();
        return CB_FALSE;
    }
    cb_log_info("Audio initialized (%d Hz)", CB_AUDIO_RATE);
    return CB_TRUE;
}

void cb_audio_shutdown(void)
{
    if (g_queue) {
        /* true: stop now and free the buffers with the queue */
        AudioQueueDispose(g_queue, true);
        g_queue = NULL;
    }
}

void cb_audio_play(cb_sfx_id id)
{
    if (!g_queue) {
        return;
    }
    pthread_mutex_lock(&g_lock);
    cb_synth_play(&g_synth, id);
    pthread_mutex_unlock(&g_lock);
}
