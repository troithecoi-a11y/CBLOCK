#ifndef CBLOCK_PLATFORM_WINDOW_H
#define CBLOCK_PLATFORM_WINDOW_H

#include "core/types.h"

/* Opaque platform window handle */
typedef struct cb_window cb_window;

typedef struct cb_window_config {
    const char *title;
    s32         width;
    s32         height;
    cb_bool     vsync;
} cb_window_config;

typedef void (*cb_resize_fn)(s32 width, s32 height, void *user_data);

cb_window *cb_window_init(const cb_window_config *cfg);
void       cb_window_poll(cb_window *win);
void       cb_window_swap(cb_window *win);
void       cb_window_shutdown(cb_window *win);
/* The exit code (core/exit_code.h) for why cb_window_init returned NULL. */
int        cb_window_error(void);

cb_bool    cb_window_should_close(const cb_window *win);
void       cb_window_request_close(cb_window *win);
void       cb_window_get_size(const cb_window *win, s32 *out_width, s32 *out_height);
void       cb_window_set_resize_callback(cb_window *win, cb_resize_fn fn, void *user_data);

/* The setting stays as it was if the driver refuses the change. */
void       cb_window_set_vsync(cb_window *win, cb_bool on);
cb_bool    cb_window_vsync(const cb_window *win);

cb_bool    cb_window_is_minimized(const cb_window *win);
void       cb_window_sleep_ms(u32 ms);

#endif /* CBLOCK_PLATFORM_WINDOW_H */
