#include <stdlib.h>
#include <SDL.h>

#include "cb_gl.h"
#include "core/log.h"
#include "platform/input.h"
#include "platform/window.h"

struct cb_window {
    SDL_Window         *handle;
    SDL_GLContext       gl_ctx;
    SDL_GameController *pad;
    s32                 width;
    s32                 height;
    cb_bool             should_close;
    cb_bool             vsync;
    cb_resize_fn        resize_fn;
    void               *resize_user_data;
};

static f32 cb_pad_apply_deadzone(Sint16 raw)
{
    f32 v;

    v = (f32)raw / 32767.0f;
    if (v > -0.18f && v < 0.18f) {
        return 0.0f;
    }
    if (v > 1.0f) {
        v = 1.0f;
    } else if (v < -1.0f) {
        v = -1.0f;
    }
    return v;
}

static void cb_window_open_first_pad(cb_window *win)
{
    int i;
    int num;

    if (!win || win->pad) {
        return;
    }
    num = SDL_NumJoysticks();
    for (i = 0; i < num; ++i) {
        if (SDL_IsGameController(i)) {
            win->pad = SDL_GameControllerOpen(i);
            if (win->pad) {
                cb_input_set_pad_connected(CB_TRUE);
                cb_log_info("Controller connected: %s",
                            SDL_GameControllerName(win->pad));
                return;
            }
        }
    }
}

static void cb_window_poll_pad(cb_window *win)
{
    SDL_GameController *pad;
    f32 lx;
    f32 ly;
    f32 rx;
    f32 ry;
    f32 l2;
    f32 r2;

    if (!win || !win->pad) {
        return;
    }
    pad = win->pad;

    cb_input_set_pad_button(CB_PAD_CROSS,
                            SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_A) ? CB_TRUE : CB_FALSE);
    cb_input_set_pad_button(CB_PAD_CIRCLE,
                            SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_B) ? CB_TRUE : CB_FALSE);
    cb_input_set_pad_button(CB_PAD_SQUARE,
                            SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_X) ? CB_TRUE : CB_FALSE);
    cb_input_set_pad_button(CB_PAD_TRIANGLE,
                            SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_Y) ? CB_TRUE : CB_FALSE);
    cb_input_set_pad_button(CB_PAD_L1,
                            SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) ? CB_TRUE : CB_FALSE);
    cb_input_set_pad_button(CB_PAD_R1,
                            SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) ? CB_TRUE : CB_FALSE);
    cb_input_set_pad_button(CB_PAD_UP,
                            SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_UP) ? CB_TRUE : CB_FALSE);
    cb_input_set_pad_button(CB_PAD_DOWN,
                            SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN) ? CB_TRUE : CB_FALSE);
    cb_input_set_pad_button(CB_PAD_LEFT,
                            SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT) ? CB_TRUE : CB_FALSE);
    cb_input_set_pad_button(CB_PAD_RIGHT,
                            SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) ? CB_TRUE : CB_FALSE);
    cb_input_set_pad_button(CB_PAD_START,
                            SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_START) ? CB_TRUE : CB_FALSE);
    cb_input_set_pad_button(CB_PAD_SELECT,
                            SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_BACK) ? CB_TRUE : CB_FALSE);

    l2 = (f32)SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT) / 32767.0f;
    r2 = (f32)SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) / 32767.0f;
    cb_input_set_pad_button(CB_PAD_L2, (l2 > 0.35f) ? CB_TRUE : CB_FALSE);
    cb_input_set_pad_button(CB_PAD_R2, (r2 > 0.35f) ? CB_TRUE : CB_FALSE);

    lx = cb_pad_apply_deadzone(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX));
    ly = cb_pad_apply_deadzone(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY));
    rx = cb_pad_apply_deadzone(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_RIGHTX));
    ry = cb_pad_apply_deadzone(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_RIGHTY));
    cb_input_set_pad_sticks(lx, ly, rx, ry);
}

void cb_window_set_vsync(cb_window *win, cb_bool on)
{
    if (!win) {
        return;
    }
    if (SDL_GL_SetSwapInterval(on ? 1 : 0) != 0) {
        cb_log_warn("Could not change vsync: %s", SDL_GetError());
        return;
    }
    win->vsync = on;
}

cb_bool cb_window_vsync(const cb_window *win)
{
    return win ? win->vsync : CB_FALSE;
}

cb_window *cb_window_init(const cb_window_config *cfg)
{
    cb_window *win;
    const char *title;
    s32 width;
    s32 height;
    int draw_w;
    int draw_h;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        cb_log_error("SDL_Init failed: %s", SDL_GetError());
        return NULL;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#if defined(__APPLE__)
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    title  = (cfg && cfg->title) ? cfg->title : "CBLOCK";
    width  = (cfg && cfg->width > 0) ? cfg->width : 854;
    height = (cfg && cfg->height > 0) ? cfg->height : 480;

    win = (cb_window *)calloc(1, sizeof(cb_window));
    if (!win) {
        cb_log_error("Failed to allocate cb_window");
        SDL_Quit();
        return NULL;
    }

    win->handle = SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        (int)width,
        (int)height,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
    );
    if (!win->handle) {
        cb_log_error("SDL_CreateWindow failed: %s", SDL_GetError());
        free(win);
        SDL_Quit();
        return NULL;
    }

    win->gl_ctx = SDL_GL_CreateContext(win->handle);
    if (!win->gl_ctx) {
        cb_log_error("SDL_GL_CreateContext failed: %s", SDL_GetError());
        SDL_DestroyWindow(win->handle);
        free(win);
        SDL_Quit();
        return NULL;
    }

    if (!cb_gl_load()) {
        cb_log_error("Failed to load OpenGL functions");
        SDL_GL_DeleteContext(win->gl_ctx);
        SDL_DestroyWindow(win->handle);
        free(win);
        SDL_Quit();
        return NULL;
    }

    cb_window_set_vsync(win, (cfg && cfg->vsync) ? CB_TRUE : CB_FALSE);

    SDL_GL_GetDrawableSize(win->handle, &draw_w, &draw_h);
    win->width        = (s32)draw_w;
    win->height       = (s32)draw_h;
    win->should_close = CB_FALSE;

    cb_input_init();
    cb_window_open_first_pad(win);
    glViewport(0, 0, draw_w, draw_h);
    cb_log_info("Window initialized (%dx%d) | GL %s",
                draw_w, draw_h, (const char *)glGetString(GL_VERSION));
    return win;
}

void cb_window_poll(cb_window *win)
{
    SDL_Event ev;
    int draw_w;
    int draw_h;

    if (!win) {
        return;
    }

    cb_input_begin_frame();

    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            win->should_close = CB_TRUE;
        } else if (ev.type == SDL_CONTROLLERDEVICEADDED) {
            cb_window_open_first_pad(win);
        } else if (ev.type == SDL_CONTROLLERDEVICEREMOVED) {
            if (win->pad &&
                SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(win->pad)) == ev.cdevice.which) {
                cb_log_info("Controller disconnected");
                SDL_GameControllerClose(win->pad);
                win->pad = NULL;
                cb_input_set_pad_connected(CB_FALSE);
                cb_window_open_first_pad(win);
            }
        } else if (ev.type == SDL_WINDOWEVENT) {
            if (ev.window.event == SDL_WINDOWEVENT_RESIZED ||
                ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                SDL_GL_GetDrawableSize(win->handle, &draw_w, &draw_h);
                if (draw_w > 0 && draw_h > 0 &&
                    ((s32)draw_w != win->width || (s32)draw_h != win->height)) {
                    win->width  = (s32)draw_w;
                    win->height = (s32)draw_h;
                    glViewport(0, 0, draw_w, draw_h);
                    if (win->resize_fn) {
                        win->resize_fn(win->width, win->height, win->resize_user_data);
                    }
                }
            }
        }
    }

    cb_window_poll_pad(win);
}

void cb_window_swap(cb_window *win)
{
    if (win && win->handle) {
        SDL_GL_SwapWindow(win->handle);
    }
}

void cb_window_shutdown(cb_window *win)
{
    if (!win) {
        return;
    }
    if (win->pad) {
        SDL_GameControllerClose(win->pad);
        win->pad = NULL;
    }
    if (win->gl_ctx) {
        SDL_GL_DeleteContext(win->gl_ctx);
    }
    if (win->handle) {
        SDL_DestroyWindow(win->handle);
    }
    free(win);
    SDL_Quit();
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

void cb_window_set_resize_callback(cb_window *win, cb_resize_fn fn, void *user_data)
{
    if (!win) {
        return;
    }
    win->resize_fn = fn;
    win->resize_user_data = user_data;
}

cb_bool cb_window_is_minimized(const cb_window *win)
{
    return (win && (SDL_GetWindowFlags(win->handle) &
                    (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN)))
               ? CB_TRUE : CB_FALSE;
}

void cb_window_sleep_ms(u32 ms)
{
    if (ms > 0U) {
        SDL_Delay((Uint32)ms);
    }
}
