#if !defined(_WIN32) && (defined(__APPLE__) || defined(__unix__) || defined(__linux__))
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 199309L
#endif
#define CB_TIME_POSIX 1
#endif

#include <time.h>
#include "core/time.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

static cb_bool g_time_initialized = CB_FALSE;
static f64     g_time_origin      = 0.0;

static f64 cb_time_raw_seconds(void)
{
#if defined(_WIN32)
    LARGE_INTEGER freq;
    LARGE_INTEGER counter;

    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);
    return (f64)counter.QuadPart / (f64)freq.QuadPart;
#elif defined(CB_TIME_POSIX)
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (f64)ts.tv_sec + (f64)ts.tv_nsec * 1e-9;
#else
    return (f64)clock() / (f64)CLOCKS_PER_SEC;
#endif
}

void cb_time_init(void)
{
    g_time_origin = cb_time_raw_seconds();
    g_time_initialized = CB_TRUE;
}

f64 cb_time_now(void)
{
    if (!g_time_initialized) {
        cb_time_init();
    }
    return cb_time_raw_seconds() - g_time_origin;
}

void cb_clock_init(cb_clock *clk, f64 fixed_dt)
{
    cb_time_init();
    clk->fixed_dt     = (fixed_dt > 0.0) ? fixed_dt : CB_FIXED_DT;
    clk->max_frame_dt = CB_MAX_FRAME_DT;
    clk->last_time    = cb_time_now();
    clk->frame_dt     = 0.0;
    clk->accumulator  = 0.0;
    clk->alpha        = 0.0;
    clk->tick_count   = 0U;
}

void cb_clock_begin_frame(cb_clock *clk)
{
    f64 now;
    f64 dt;

    now = cb_time_now();
    dt  = now - clk->last_time;
    clk->last_time = now;

    if (dt < 0.0) {
        dt = 0.0;
    } else if (dt > clk->max_frame_dt) {
        dt = clk->max_frame_dt;
    }

    clk->frame_dt     = dt;
    clk->accumulator += dt;
}

cb_bool cb_clock_step(cb_clock *clk)
{
    if (clk->accumulator >= clk->fixed_dt) {
        clk->accumulator -= clk->fixed_dt;
        clk->tick_count  += 1U;
        return CB_TRUE;
    }
    clk->alpha = clk->accumulator / clk->fixed_dt;
    return CB_FALSE;
}

void cb_clock_reset(cb_clock *clk)
{
    clk->last_time   = cb_time_now();
    clk->accumulator = 0.0;
    clk->alpha       = 0.0;
}
