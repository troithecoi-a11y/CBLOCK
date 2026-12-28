#ifndef CBLOCK_CORE_TIME_H
#define CBLOCK_CORE_TIME_H

#include "core/types.h"

#define CB_TICK_RATE    60.0
#define CB_FIXED_DT     (1.0 / CB_TICK_RATE)
#define CB_MAX_FRAME_DT 0.25

/* Initialize the monotonic clock origin (optional; lazy-inited on first call). */
void cb_time_init(void);

/* Return monotonic elapsed time in seconds since cb_time_init(). */
f64 cb_time_now(void);

/* Fixed-timestep accumulator with render interpolation factor (alpha). */
typedef struct cb_clock {
    f64 fixed_dt;
    f64 max_frame_dt;
    f64 last_time;
    f64 frame_dt;
    f64 accumulator;
    f64 alpha;
    u32 tick_count;
} cb_clock;

void    cb_clock_init(cb_clock *clk, f64 fixed_dt);
void    cb_clock_begin_frame(cb_clock *clk);
cb_bool cb_clock_step(cb_clock *clk);
/* Drop time that has not been simulated yet (call while the game is paused). */
void    cb_clock_reset(cb_clock *clk);

#endif /* CBLOCK_CORE_TIME_H */
