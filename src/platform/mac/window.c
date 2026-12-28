/* A Cocoa window with an OpenGL context, in plain C: Cocoa objects are sent
 * their messages through the Objective-C runtime. */
/* First, so its deprecation switch is set before CoreVideo pulls in OpenGL */
#include "cb_gl.h"

#include <pthread.h>
#include <stdlib.h>
#include <sys/time.h>

#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreVideo/CoreVideo.h>
#include <IOKit/pwr_mgt/IOPMLib.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <unistd.h>

#include "core/exit_code.h"
#include "core/log.h"
#include "platform/input.h"
#include "platform/quit.h"
#include "platform/window.h"

#include "pad.h"

/* objc_msgSend must be called through the exact signature of each method */
#define CB_SEND(ret, args) ((ret (*) args)objc_msgSend)
#if defined(__x86_64__)
#define CB_SEND_RECT(args) ((void (*) args)objc_msgSend_stret)
#endif

#define CB_STYLE_MASK    15UL /* titled, closable, miniaturisable, resizable */
#define CB_BUFFERED      2UL
#define CB_KEY_DOWN      10UL
#define CB_KEY_UP        11UL
#define CB_COMMAND_FLAG  (1UL << 20)

struct cb_window {
    CVDisplayLinkRef link;    /* signals each screen refresh */
    pthread_mutex_t  lock;
    pthread_cond_t   refreshed;
    unsigned long    refreshes;
    unsigned long    shown;   /* the refresh the last frame waited for */
    IOPMAssertionID awake;    /* keeps the display on; 0 if not held */
    id           app;
    id           handle;
    id           view;
    id           context;
    id           delegate;
    s32          width;
    s32          height;
    cb_bool      should_close;
    cb_bool      vsync;
    cb_resize_fn resize_fn;
    void        *resize_user_data;
};

/* The delegate's methods have no other way to reach the window */
static cb_window *g_window = NULL;
static int g_error = CB_EXIT_OK;

static id cb_class(const char *name)
{
    return (id)objc_getClass(name);
}

static id cb_msg(id target, const char *selector)
{
    return CB_SEND(id, (id, SEL))(target, sel_registerName(selector));
}

static id cb_msg_id(id target, const char *selector, id arg)
{
    return CB_SEND(id, (id, SEL, id))(target, sel_registerName(selector), arg);
}

static void cb_msg_long(id target, const char *selector, long arg)
{
    CB_SEND(void, (id, SEL, long))(target, sel_registerName(selector), arg);
}

static void cb_msg_bool(id target, const char *selector, BOOL arg)
{
    CB_SEND(void, (id, SEL, BOOL))(target, sel_registerName(selector), arg);
}

static cb_bool cb_msg_is(id target, const char *selector)
{
    return CB_SEND(BOOL, (id, SEL))(target, sel_registerName(selector))
               ? CB_TRUE : CB_FALSE;
}

static id cb_string(const char *text)
{
    return CB_SEND(id, (id, SEL, const char *))(
        cb_class("NSString"), sel_registerName("stringWithUTF8String:"), text);
}

static id cb_new(const char *name)
{
    return cb_msg(cb_msg(cb_class(name), "alloc"), "init");
}

static BOOL cb_should_close_window(id self, SEL cmd, id sender)
{
    (void)self;
    (void)cmd;
    (void)sender;
    if (g_window) {
        g_window->should_close = CB_TRUE;
    }
    return (BOOL)0; /* the game closes itself, after saving */
}

static unsigned long cb_should_terminate(id self, SEL cmd, id sender)
{
    (void)cb_should_close_window(self, cmd, sender);
    return 0UL; /* cancel: exit through the game loop */
}

static id cb_make_delegate(void)
{
    Class cls;

    cls = objc_getClass("CBDelegate") ? (Class)objc_getClass("CBDelegate") : Nil;
    if (!cls) {
        cls = objc_allocateClassPair((Class)objc_getClass("NSObject"),
                                     "CBDelegate", 0);
        class_addMethod(cls, sel_registerName("windowShouldClose:"),
                        (IMP)cb_should_close_window, "B@:@");
        class_addMethod(cls, sel_registerName("applicationShouldTerminate:"),
                        (IMP)cb_should_terminate, "Q@:@");
        objc_registerClassPair(cls);
    }
    return cb_msg(cb_msg((id)cls, "alloc"), "init");
}

/* A menu bar with Quit, so Command-Q works as in any Mac program. */
static void cb_make_menu(id app)
{
    id bar;
    id item;
    id menu;
    id quit;

    bar  = cb_new("NSMenu");
    item = cb_new("NSMenuItem");
    menu = cb_new("NSMenu");
    quit = CB_SEND(id, (id, SEL, id, SEL, id))(
        cb_msg(cb_class("NSMenuItem"), "alloc"),
        sel_registerName("initWithTitle:action:keyEquivalent:"),
        cb_string("Quit CBLOCK"), sel_registerName("terminate:"),
        cb_string("q"));
    cb_msg_id(menu, "addItem:", quit);
    cb_msg_id(item, "setSubmenu:", menu);
    cb_msg_id(bar, "addItem:", item);
    cb_msg_id(app, "setMainMenu:", bar);
}

/* The size of the picture in pixels, which on a Retina screen is larger than
 * the window's size in points. */
static void cb_drawable_size(const cb_window *win, s32 *w, s32 *h)
{
    CGRect bounds;
    CGRect pixels;

#if defined(__x86_64__)
    CB_SEND_RECT((CGRect *, id, SEL))(&bounds, win->view,
                                      sel_registerName("bounds"));
    CB_SEND_RECT((CGRect *, id, SEL, CGRect))(
        &pixels, win->view, sel_registerName("convertRectToBacking:"), bounds);
#else
    bounds = CB_SEND(CGRect, (id, SEL))(win->view, sel_registerName("bounds"));
    pixels = CB_SEND(CGRect, (id, SEL, CGRect))(
        win->view, sel_registerName("convertRectToBacking:"), bounds);
#endif
    *w = (s32)pixels.size.width;
    *h = (s32)pixels.size.height;
}

/* The OpenGL swap interval does not hold a windowed program to the screen's
 * rate on current Macs, so VSync waits for the display link instead. Apple
 * has deprecated it along with OpenGL. */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"

static CVReturn cb_on_refresh(CVDisplayLinkRef link, const CVTimeStamp *now,
                              const CVTimeStamp *output, CVOptionFlags in,
                              CVOptionFlags *out, void *user)
{
    cb_window *win;

    (void)link;
    (void)now;
    (void)output;
    (void)in;
    (void)out;
    win = (cb_window *)user;
    pthread_mutex_lock(&win->lock);
    win->refreshes += 1UL;
    pthread_cond_signal(&win->refreshed);
    pthread_mutex_unlock(&win->lock);
    return kCVReturnSuccess;
}

static void cb_window_stop_link(cb_window *win)
{
    if (win->link) {
        CVDisplayLinkStop(win->link);
        CVDisplayLinkRelease(win->link);
        win->link = NULL;
    }
}

static cb_bool cb_window_start_link(cb_window *win)
{
    if (CVDisplayLinkCreateWithActiveCGDisplays(&win->link) !=
        kCVReturnSuccess) {
        win->link = NULL;
        return CB_FALSE;
    }
    CVDisplayLinkSetOutputCallback(win->link, cb_on_refresh, win);
    if (CVDisplayLinkStart(win->link) != kCVReturnSuccess) {
        cb_window_stop_link(win);
        return CB_FALSE;
    }
    return CB_TRUE;
}

#pragma clang diagnostic pop

/* Block until the screen has refreshed since the last frame. The time limit
 * keeps the game running if the signal stops, as when the screen sleeps. */
static void cb_window_wait_refresh(cb_window *win)
{
    struct timeval now;
    struct timespec limit;

    gettimeofday(&now, NULL);
    limit.tv_sec  = now.tv_sec;
    limit.tv_nsec = (long)now.tv_usec * 1000L + 100000000L;
    if (limit.tv_nsec >= 1000000000L) {
        limit.tv_sec  += 1;
        limit.tv_nsec -= 1000000000L;
    }
    pthread_mutex_lock(&win->lock);
    while (win->refreshes == win->shown) {
        if (pthread_cond_timedwait(&win->refreshed, &win->lock, &limit) != 0) {
            break;
        }
    }
    win->shown = win->refreshes;
    pthread_mutex_unlock(&win->lock);
}

void cb_window_set_vsync(cb_window *win, cb_bool on)
{
    int interval;

    if (!win || !win->context) {
        return;
    }
    /* Never let OpenGL wait as well */
    interval = 0;
    CB_SEND(void, (id, SEL, const int *, long))(
        win->context, sel_registerName("setValues:forParameter:"), &interval,
        222L); /* NSOpenGLContextParameterSwapInterval */
    if (!on) {
        cb_window_stop_link(win);
        win->vsync = CB_FALSE;
    } else if (win->link || cb_window_start_link(win)) {
        win->vsync = CB_TRUE;
    } else {
        cb_log_warn("Could not turn on vsync");
    }
}

cb_bool cb_window_vsync(const cb_window *win)
{
    return win ? win->vsync : CB_FALSE;
}

static cb_bool cb_window_make_context(cb_window *win)
{
    /* OpenGL 3.2 core profile (which gives the newest the Mac has), double
     * buffered, 24-bit colour and depth, hardware accelerated */
    static const unsigned int attribs[] = {
        99, 0x3200, 5, 8, 24, 12, 24, 73, 0
    };
    id format;

    format = CB_SEND(id, (id, SEL, const unsigned int *))(
        cb_msg(cb_class("NSOpenGLPixelFormat"), "alloc"),
        sel_registerName("initWithAttributes:"), attribs);
    if (!format) {
        return CB_FALSE;
    }
    win->context = CB_SEND(id, (id, SEL, id, id))(
        cb_msg(cb_class("NSOpenGLContext"), "alloc"),
        sel_registerName("initWithFormat:shareContext:"), format, nil);
    cb_msg(format, "release");
    if (!win->context) {
        return CB_FALSE;
    }
    cb_msg_id(win->context, "setView:", win->view);
    cb_msg(win->context, "makeCurrentContext");
    return CB_TRUE;
}

int cb_window_error(void)
{
    return g_error;
}

cb_window *cb_window_init(const cb_window_config *cfg)
{
    cb_window *win;
    const char *title;
    CGRect rect;
    id pool;

    title = (cfg && cfg->title) ? cfg->title : "CBLOCK";
    win = (cb_window *)calloc(1, sizeof(cb_window));
    if (!win) {
        cb_log_error("Failed to allocate cb_window");
        g_error = CB_EXIT_NO_MEMORY;
        return NULL;
    }
    pthread_mutex_init(&win->lock, NULL);
    pthread_cond_init(&win->refreshed, NULL);
    g_window = win;
    pool = cb_new("NSAutoreleasePool");

    win->app = cb_msg(cb_class("NSApplication"), "sharedApplication");
    cb_msg_long(win->app, "setActivationPolicy:", 0L); /* a normal program */
    win->delegate = cb_make_delegate();
    cb_msg_id(win->app, "setDelegate:", win->delegate);
    cb_make_menu(win->app);
    cb_msg(win->app, "finishLaunching");

    rect.origin.x    = 0;
    rect.origin.y    = 0;
    rect.size.width  = (cfg && cfg->width > 0) ? cfg->width : 854;
    rect.size.height = (cfg && cfg->height > 0) ? cfg->height : 480;
    win->handle = CB_SEND(id, (id, SEL, CGRect, unsigned long, unsigned long,
                               BOOL))(
        cb_msg(cb_class("NSWindow"), "alloc"),
        sel_registerName("initWithContentRect:styleMask:backing:defer:"),
        rect, CB_STYLE_MASK, CB_BUFFERED, (BOOL)0);
    if (!win->handle) {
        cb_log_error("Could not create the window");
        g_error = CB_EXIT_NO_DISPLAY;
        cb_window_shutdown(win);
        cb_msg(pool, "drain");
        return NULL;
    }
    cb_msg_bool(win->handle, "setReleasedWhenClosed:", (BOOL)0);
    cb_msg_id(win->handle, "setTitle:", cb_string(title));
    cb_msg_id(win->handle, "setDelegate:", win->delegate);
    cb_msg(win->handle, "center");
    win->view = cb_msg(win->handle, "contentView");
    cb_msg_bool(win->view, "setWantsBestResolutionOpenGLSurface:", (BOOL)1);

    if (!cb_window_make_context(win)) {
        cb_log_error("Could not start OpenGL 3.3");
        g_error = CB_EXIT_NO_OPENGL;
        cb_window_shutdown(win);
        cb_msg(pool, "drain");
        return NULL;
    }
    cb_msg_id(win->handle, "makeKeyAndOrderFront:", nil);
    cb_msg_bool(win->app, "activateIgnoringOtherApps:", (BOOL)1);

    cb_window_set_vsync(win, (cfg && cfg->vsync) ? CB_TRUE : CB_FALSE);
    cb_drawable_size(win, &win->width, &win->height);
    /* Playing with a controller does not count as using the computer, so ask
     * for the display to stay on */
    if (IOPMAssertionCreateWithName(
            kIOPMAssertionTypePreventUserIdleDisplaySleep,
            kIOPMAssertionLevelOn, CFSTR("CBLOCK is being played"),
            &win->awake) != kIOReturnSuccess) {
        win->awake = 0;
    }
    cb_quit_install();
    cb_input_init();
    cb_pad_open();
    glViewport(0, 0, (GLsizei)win->width, (GLsizei)win->height);
    cb_log_info("Window initialized (%dx%d) | GL %s", (int)win->width,
                (int)win->height, (const char *)glGetString(GL_VERSION));
    cb_msg(pool, "drain");
    return win;
}

static void cb_window_handle_events(cb_window *win)
{
    id past;

    past = cb_msg(cb_class("NSDate"), "distantPast");
    for (;;) {
        id event;
        unsigned long type;

        event = CB_SEND(id, (id, SEL, unsigned long, id, id, BOOL))(
            win->app,
            sel_registerName("nextEventMatchingMask:untilDate:inMode:dequeue:"),
            ~0UL, past, (id)kCFRunLoopDefaultMode, (BOOL)1);
        if (!event) {
            break;
        }
        type = CB_SEND(unsigned long, (id, SEL))(event,
                                                 sel_registerName("type"));
        /* The game reads no keys. Only Command shortcuts go on to Cocoa,
         * which would otherwise beep at every key press */
        if ((type == CB_KEY_DOWN || type == CB_KEY_UP) &&
            !(CB_SEND(unsigned long, (id, SEL))(
                  event, sel_registerName("modifierFlags")) &
              CB_COMMAND_FLAG)) {
            continue;
        }
        cb_msg_id(win->app, "sendEvent:", event);
    }
}

void cb_window_poll(cb_window *win)
{
    id pool;
    s32 w;
    s32 h;

    if (!win) {
        return;
    }
    pool = cb_new("NSAutoreleasePool");
    cb_input_begin_frame();
    cb_window_handle_events(win);

    cb_drawable_size(win, &w, &h);
    if (w > 0 && h > 0 && (w != win->width || h != win->height)) {
        win->width  = w;
        win->height = h;
        cb_msg(win->context, "update");
        glViewport(0, 0, (GLsizei)w, (GLsizei)h);
        if (win->resize_fn) {
            win->resize_fn(w, h, win->resize_user_data);
        }
    }

    if (cb_quit_requested()) {
        win->should_close = CB_TRUE;
    }
    cb_pad_poll(cb_msg_is(win->handle, "isKeyWindow"));
    cb_msg(pool, "drain");
}

void cb_window_swap(cb_window *win)
{
    id pool;

    if (!win || !win->context) {
        return;
    }
    if (win->vsync) {
        cb_window_wait_refresh(win);
    }
    /* flushBuffer makes temporary objects, which need a pool to be freed in */
    pool = cb_new("NSAutoreleasePool");
    cb_msg(win->context, "flushBuffer");
    cb_msg(pool, "drain");
}

void cb_window_shutdown(cb_window *win)
{
    if (!win) {
        return;
    }
    cb_pad_close();
    if (win->awake) {
        IOPMAssertionRelease(win->awake);
    }
    cb_window_stop_link(win);
    pthread_mutex_destroy(&win->lock);
    pthread_cond_destroy(&win->refreshed);
    if (win->context) {
        cb_msg(cb_class("NSOpenGLContext"), "clearCurrentContext");
        cb_msg(win->context, "release");
    }
    if (win->handle) {
        cb_msg_id(win->handle, "setDelegate:", nil);
        cb_msg(win->handle, "close");
        cb_msg(win->handle, "release");
    }
    g_window = NULL;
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
    if (!win) {
        return CB_FALSE;
    }
    return (cb_msg_is(win->handle, "isMiniaturized") ||
            cb_msg_is(win->app, "isHidden")) ? CB_TRUE : CB_FALSE;
}

void cb_window_sleep_ms(u32 ms)
{
    usleep((useconds_t)ms * 1000U);
}
