#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "cb_gl.h"

#include <GL/glx.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "core/exit_code.h"
#include "core/log.h"
#include "core/time.h"
#include "platform/input.h"
#include "platform/quit.h"
#include "platform/window.h"

#include "pad.h"

struct cb_window {
    Display     *dpy;
    Window       handle;
    Colormap     colormap;
    GLXContext   ctx;
    Atom         wm_delete;
    Atom         wm_state;
    Atom         wm_hidden;
    s32          width;
    s32          height;
    cb_bool      should_close;
    cb_bool      vsync;
    cb_bool      mapped;
    cb_bool      hidden;
    cb_bool      focused;
    f64          next_awake; /* when to hold off the screensaver again */
    cb_resize_fn resize_fn;
    void        *resize_user_data;
};

static cb_bool g_context_failed = CB_FALSE;
static int g_error = CB_EXIT_OK;

/* Xlib ends the program on an error unless one of these is installed */
static int cb_context_error(Display *dpy, XErrorEvent *ev)
{
    (void)dpy;
    (void)ev;
    g_context_failed = CB_TRUE;
    return 0;
}

static cb_bool cb_window_make_context(cb_window *win, GLXFBConfig config)
{
    static const int attribs[] = {
        GLX_CONTEXT_MAJOR_VERSION_ARB, 3,
        GLX_CONTEXT_MINOR_VERSION_ARB, 3,
        GLX_CONTEXT_PROFILE_MASK_ARB, GLX_CONTEXT_CORE_PROFILE_BIT_ARB,
        None
    };
    PFNGLXCREATECONTEXTATTRIBSARBPROC create;
    int (*old_handler)(Display *, XErrorEvent *);

    create = (PFNGLXCREATECONTEXTATTRIBSARBPROC)glXGetProcAddressARB(
        (const GLubyte *)"glXCreateContextAttribsARB");
    if (!create) {
        return CB_FALSE;
    }
    g_context_failed = CB_FALSE;
    old_handler = XSetErrorHandler(cb_context_error);
    win->ctx = create(win->dpy, config, NULL, True, attribs);
    XSync(win->dpy, False);
    XSetErrorHandler(old_handler);
    if (!win->ctx || g_context_failed) {
        return CB_FALSE;
    }
    return glXMakeCurrent(win->dpy, win->handle, win->ctx) ? CB_TRUE : CB_FALSE;
}

static cb_bool cb_window_has_extension(const cb_window *win, const char *name)
{
    const char *list;
    const char *at;
    size_t len;

    list = glXQueryExtensionsString(win->dpy, DefaultScreen(win->dpy));
    len  = strlen(name);
    for (at = list; at && (at = strstr(at, name)) != NULL; at += len) {
        if ((at == list || at[-1] == ' ') &&
            (at[len] == ' ' || at[len] == '\0')) {
            return CB_TRUE;
        }
    }
    return CB_FALSE;
}

void cb_window_set_vsync(cb_window *win, cb_bool on)
{
    if (!win) {
        return;
    }
    if (cb_window_has_extension(win, "GLX_EXT_swap_control")) {
        PFNGLXSWAPINTERVALEXTPROC set;

        set = (PFNGLXSWAPINTERVALEXTPROC)glXGetProcAddressARB(
            (const GLubyte *)"glXSwapIntervalEXT");
        if (set) {
            set(win->dpy, win->handle, on ? 1 : 0);
            win->vsync = on;
            return;
        }
    }
    if (cb_window_has_extension(win, "GLX_MESA_swap_control")) {
        PFNGLXSWAPINTERVALMESAPROC set;

        set = (PFNGLXSWAPINTERVALMESAPROC)glXGetProcAddressARB(
            (const GLubyte *)"glXSwapIntervalMESA");
        if (set && set(on ? 1U : 0U) == 0) {
            win->vsync = on;
            return;
        }
    }
    cb_log_warn("Could not change vsync");
}

cb_bool cb_window_vsync(const cb_window *win)
{
    return win ? win->vsync : CB_FALSE;
}

int cb_window_error(void)
{
    return g_error;
}

cb_window *cb_window_init(const cb_window_config *cfg)
{
    static const int wanted[] = {
        GLX_X_RENDERABLE, True,
        GLX_DRAWABLE_TYPE, GLX_WINDOW_BIT,
        GLX_RENDER_TYPE, GLX_RGBA_BIT,
        GLX_RED_SIZE, 8,
        GLX_GREEN_SIZE, 8,
        GLX_BLUE_SIZE, 8,
        GLX_DEPTH_SIZE, 24,
        GLX_DOUBLEBUFFER, True,
        None
    };
    cb_window *win;
    const char *title;
    GLXFBConfig *configs;
    GLXFBConfig config;
    XVisualInfo *visual;
    int i;
    XSetWindowAttributes swa;
    XSizeHints hints;
    XClassHint names;
    int count;
    int screen;
    int x;
    int y;

    title = (cfg && cfg->title) ? cfg->title : "CBLOCK";
    win = (cb_window *)calloc(1, sizeof(cb_window));
    if (!win) {
        cb_log_error("Failed to allocate cb_window");
        g_error = CB_EXIT_NO_MEMORY;
        return NULL;
    }
    win->width  = (cfg && cfg->width > 0) ? cfg->width : 854;
    win->height = (cfg && cfg->height > 0) ? cfg->height : 480;

    win->dpy = XOpenDisplay(NULL);
    if (!win->dpy) {
        cb_log_error("Cannot reach the X server (is DISPLAY set?)");
        g_error = CB_EXIT_NO_DISPLAY;
        free(win);
        return NULL;
    }
    screen = DefaultScreen(win->dpy);

    count   = 0;
    configs = glXChooseFBConfig(win->dpy, screen, wanted, &count);
    /* Prefer a visual as deep as the screen's: deeper ones are see-through */
    config = NULL;
    visual = NULL;
    for (i = 0; configs && i < count; ++i) {
        XVisualInfo *found;

        found = glXGetVisualFromFBConfig(win->dpy, configs[i]);
        if (!found) {
            continue;
        }
        if (!visual || found->depth == DefaultDepth(win->dpy, screen)) {
            if (visual) {
                XFree(visual);
            }
            visual = found;
            config = configs[i];
            if (found->depth == DefaultDepth(win->dpy, screen)) {
                break;
            }
        } else {
            XFree(found);
        }
    }
    if (!visual) {
        cb_log_error("No suitable OpenGL visual");
        g_error = CB_EXIT_NO_OPENGL;
        if (configs) {
            XFree(configs);
        }
        XCloseDisplay(win->dpy);
        free(win);
        return NULL;
    }

    win->colormap = XCreateColormap(win->dpy, RootWindow(win->dpy, screen),
                                    visual->visual, AllocNone);
    memset(&swa, 0, sizeof(swa));
    swa.colormap     = win->colormap;
    swa.border_pixel = 0; /* required when the depth differs from the root's */
    swa.event_mask   = StructureNotifyMask | PropertyChangeMask |
                       FocusChangeMask;
    x = (DisplayWidth(win->dpy, screen) - (int)win->width) / 2;
    y = (DisplayHeight(win->dpy, screen) - (int)win->height) / 2;
    win->handle = XCreateWindow(win->dpy, RootWindow(win->dpy, screen), x, y,
                                (unsigned)win->width, (unsigned)win->height, 0,
                                visual->depth, InputOutput, visual->visual,
                                CWColormap | CWBorderPixel | CWEventMask, &swa);
    XFree(visual);

    memset(&hints, 0, sizeof(hints));
    hints.flags = PPosition;
    hints.x = x;
    hints.y = y;
    XSetWMNormalHints(win->dpy, win->handle, &hints);
    XStoreName(win->dpy, win->handle, title);
    /* Matches the installed menu entry, so the taskbar shows its icon */
    names.res_name  = (char *)"cblock";
    names.res_class = (char *)"CBLOCK";
    XSetClassHint(win->dpy, win->handle, &names);
    win->wm_delete = XInternAtom(win->dpy, "WM_DELETE_WINDOW", False);
    win->wm_state  = XInternAtom(win->dpy, "_NET_WM_STATE", False);
    win->wm_hidden = XInternAtom(win->dpy, "_NET_WM_STATE_HIDDEN", False);
    XSetWMProtocols(win->dpy, win->handle, &win->wm_delete, 1);
    XMapWindow(win->dpy, win->handle);
    win->mapped  = CB_TRUE;
    win->focused = CB_TRUE; /* until told otherwise */

    if (!cb_window_make_context(win, config) || !cb_gl_load()) {
        cb_log_error("Could not start OpenGL 3.3");
        g_error = CB_EXIT_NO_OPENGL;
        XFree(configs);
        cb_window_shutdown(win);
        return NULL;
    }
    XFree(configs);

    cb_window_set_vsync(win, (cfg && cfg->vsync) ? CB_TRUE : CB_FALSE);
    cb_quit_install();
    cb_input_init();
    cb_pad_open();
    glViewport(0, 0, (GLsizei)win->width, (GLsizei)win->height);
    cb_log_info("Window initialized (%dx%d) | GL %s", (int)win->width,
                (int)win->height, (const char *)glGetString(GL_VERSION));
    return win;
}

/* Whether the window manager has marked the window as minimised. */
static cb_bool cb_window_state_hidden(const cb_window *win)
{
    Atom type;
    int format;
    unsigned long count;
    unsigned long left;
    unsigned char *data;
    unsigned long i;
    cb_bool hidden;

    data = NULL;
    hidden = CB_FALSE;
    if (XGetWindowProperty(win->dpy, win->handle, win->wm_state, 0L, 32L, False,
                           XA_ATOM, &type, &format, &count, &left,
                           &data) == Success && data && type == XA_ATOM) {
        for (i = 0UL; i < count; ++i) {
            if (((const Atom *)data)[i] == win->wm_hidden) {
                hidden = CB_TRUE;
            }
        }
    }
    if (data) {
        XFree(data);
    }
    return hidden;
}

void cb_window_poll(cb_window *win)
{
    XEvent ev;

    if (!win) {
        return;
    }
    cb_input_begin_frame();

    while (XPending(win->dpy) > 0) {
        XNextEvent(win->dpy, &ev);
        if (ev.type == ClientMessage &&
            (Atom)ev.xclient.data.l[0] == win->wm_delete) {
            win->should_close = CB_TRUE;
        } else if ((ev.type == FocusIn || ev.type == FocusOut) &&
                   ev.xfocus.mode != NotifyGrab &&
                   ev.xfocus.mode != NotifyUngrab &&
                   ev.xfocus.detail != NotifyPointer) {
            win->focused = (ev.type == FocusIn) ? CB_TRUE : CB_FALSE;
        } else if (ev.type == MapNotify) {
            win->mapped = CB_TRUE;
        } else if (ev.type == UnmapNotify) {
            win->mapped = CB_FALSE;
        } else if (ev.type == PropertyNotify &&
                   ev.xproperty.atom == win->wm_state) {
            win->hidden = cb_window_state_hidden(win);
        } else if (ev.type == ConfigureNotify) {
            s32 w;
            s32 h;

            w = (s32)ev.xconfigure.width;
            h = (s32)ev.xconfigure.height;
            if (w > 0 && h > 0 && (w != win->width || h != win->height)) {
                win->width  = w;
                win->height = h;
                glViewport(0, 0, (GLsizei)w, (GLsizei)h);
                if (win->resize_fn) {
                    win->resize_fn(w, h, win->resize_user_data);
                }
            }
        }
    }

    /* Holds off the X screensaver. Wayland desktops do not see this */
    if (cb_time_now() >= win->next_awake) {
        XResetScreenSaver(win->dpy);
        win->next_awake = cb_time_now() + 30.0;
    }
    if (cb_quit_requested()) {
        win->should_close = CB_TRUE;
    }
    cb_pad_poll(win->focused);
}

void cb_window_swap(cb_window *win)
{
    if (win && win->dpy) {
        glXSwapBuffers(win->dpy, win->handle);
    }
}

void cb_window_shutdown(cb_window *win)
{
    if (!win) {
        return;
    }
    cb_pad_close();
    if (win->dpy) {
        if (win->ctx) {
            glXMakeCurrent(win->dpy, None, NULL);
            glXDestroyContext(win->dpy, win->ctx);
        }
        if (win->handle) {
            XDestroyWindow(win->dpy, win->handle);
        }
        if (win->colormap) {
            XFreeColormap(win->dpy, win->colormap);
        }
        XCloseDisplay(win->dpy);
    }
    free(win);
}

cb_bool cb_window_should_close(const cb_window *win)
{
    return win ? win->should_close : CB_TRUE;
}

void cb_window_request_close(cb_window *win)
{
    if (win) {
        win->should_close = CB_TRUE;
    }
}

void cb_window_get_size(const cb_window *win, s32 *out_width, s32 *out_height)
{
    if (!win) {
        return;
    }
    if (out_width) {
        *out_width = win->width;
    }
    if (out_height) {
        *out_height = win->height;
    }
}

void cb_window_set_resize_callback(cb_window *win, cb_resize_fn fn,
                                   void *user_data)
{
    if (!win) {
        return;
    }
    win->resize_fn = fn;
    win->resize_user_data = user_data;
}

cb_bool cb_window_is_minimized(const cb_window *win)
{
    return (win && (!win->mapped || win->hidden)) ? CB_TRUE : CB_FALSE;
}

void cb_window_sleep_ms(u32 ms)
{
    struct timespec ts;

    ts.tv_sec  = (time_t)(ms / 1000U);
    ts.tv_nsec = (long)(ms % 1000U) * 1000000L;
    nanosleep(&ts, NULL);
}
