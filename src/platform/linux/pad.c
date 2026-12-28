#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <linux/input.h>
#include <sys/ioctl.h>

#include "core/log.h"
#include "core/time.h"
#include "platform/input.h"
#include "platform/padmap.h"

#include "pad.h"

#define CB_PAD_DEVICES 64
#define CB_PAD_AXES    0x12 /* up to and including the second hat axis */
#define CB_PAD_RESCAN  1.0  /* seconds between searches when none is open */

static int                  g_fd = -1;
static cb_pad_state         g_state;
static struct input_absinfo g_axis[CB_PAD_AXES];
static f64                  g_next_scan = 0.0;
static cb_bool              g_warned_access = CB_FALSE;
static cb_bool              g_denied        = CB_FALSE;

static void cb_pad_feed(u32 type, u32 code, s32 value)
{
    s32 min;
    s32 max;

    min = 0;
    max = 1;
    if (type == EV_ABS && code < CB_PAD_AXES) {
        min = (s32)g_axis[code].minimum;
        max = (s32)g_axis[code].maximum;
    }
    cb_padmap_xpad(&g_state, type, code, value, min, max);
}

/* Read where everything is now, rather than waiting for it to change. */
static void cb_pad_resync(void)
{
    u8 keys[KEY_MAX / 8 + 1];
    u32 code;

    memset(keys, 0, sizeof(keys));
    if (ioctl(g_fd, EVIOCGKEY(sizeof(keys)), keys) >= 0) {
        for (code = BTN_SOUTH; code <= BTN_START; ++code) {
            cb_pad_feed(EV_KEY, code,
                        (keys[code / 8U] >> (code % 8U)) & 1);
        }
    }
    for (code = 0U; code < CB_PAD_AXES; ++code) {
        if (ioctl(g_fd, EVIOCGABS(code), &g_axis[code]) >= 0) {
            cb_pad_feed(EV_ABS, code, (s32)g_axis[code].value);
        }
    }
}

static cb_bool cb_pad_try(int index)
{
    char path[32];
    char name[128];
    u8 keys[KEY_MAX / 8 + 1];
    struct input_id id;
    int fd;

    sprintf(path, "/dev/input/event%d", index);
    fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) {
        if (errno == EACCES) {
            g_denied = CB_TRUE;
        }
        return CB_FALSE;
    }
    memset(keys, 0, sizeof(keys));
    if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keys)), keys) < 0 ||
        !cb_padmap_is_gamepad(keys, sizeof(keys))) {
        close(fd);
        return CB_FALSE;
    }

    g_fd = fd;
    memset(&g_state, 0, sizeof(g_state));
    memset(g_axis, 0, sizeof(g_axis));
    memset(name, 0, sizeof(name));
    memset(&id, 0, sizeof(id));
    ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name);
    ioctl(fd, EVIOCGID, &id);
    cb_log_info("Controller connected: %s (%04x:%04x)", name,
                (unsigned)id.vendor, (unsigned)id.product);
    cb_input_set_pad_connected(CB_TRUE);
    cb_pad_resync();
    return CB_TRUE;
}

cb_bool cb_pad_open(void)
{
    int i;

    g_next_scan = cb_time_now() + CB_PAD_RESCAN;
    for (i = 0; i < CB_PAD_DEVICES && g_fd < 0; ++i) {
        cb_pad_try(i);
    }
    /* Keyboards and mice are normally unreadable: only worth saying when no
     * controller turned up */
    if (g_fd < 0 && g_denied && !g_warned_access) {
        cb_log_warn("No controller found, and some of /dev/input may not be "
                    "read. If one is plugged in, check its permissions.");
        g_warned_access = CB_TRUE;
    }
    return (g_fd >= 0) ? CB_TRUE : CB_FALSE;
}

void cb_pad_close(void)
{
    if (g_fd >= 0) {
        close(g_fd);
        g_fd = -1;
    }
    memset(&g_state, 0, sizeof(g_state));
    cb_input_set_pad_connected(CB_FALSE);
}

void cb_pad_poll(cb_bool focused)
{
    struct input_event ev;
    long got;

    if (g_fd < 0) {
        if (cb_time_now() >= g_next_scan) {
            cb_pad_open();
        }
        if (g_fd < 0) {
            return;
        }
    }
    for (;;) {
        got = (long)read(g_fd, &ev, sizeof(ev));
        if (got != (long)sizeof(ev)) {
            break;
        }
        if (ev.type == EV_SYN && ev.code == SYN_DROPPED) {
            cb_pad_resync(); /* events were lost */
        } else if (ev.type == EV_KEY || ev.type == EV_ABS) {
            cb_pad_feed(ev.type, ev.code, (s32)ev.value);
        }
    }
    if (got < 0 && errno != EAGAIN && errno != EINTR) {
        cb_log_info("Controller disconnected");
        cb_pad_close();
        return;
    }
    cb_padmap_deliver(&g_state, focused);
}
