#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include "core/log.h"

static cb_log_level g_min_level = CB_LOG_INFO;

static void cb_log_vwrite(cb_log_level level, const char *fmt, va_list args)
{
    FILE *out;
    const char *tag;

    if (level < g_min_level) {
        return;
    }

    switch (level) {
        case CB_LOG_INFO:
            out = stdout;
            tag = "INFO";
            break;
        case CB_LOG_WARN:
            out = stderr;
            tag = "WARN";
            break;
        case CB_LOG_ERROR:
        default:
            out = stderr;
            tag = "ERROR";
            break;
    }

    fprintf(out, "[%s] ", tag);
    vfprintf(out, fmt, args);
    fputc('\n', out);
    fflush(out);
}

void cb_log_set_level(cb_log_level min_level)
{
    g_min_level = min_level;
}

void cb_log_info(const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    cb_log_vwrite(CB_LOG_INFO, fmt, args);
    va_end(args);
}

void cb_log_warn(const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    cb_log_vwrite(CB_LOG_WARN, fmt, args);
    va_end(args);
}

void cb_log_error(const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    cb_log_vwrite(CB_LOG_ERROR, fmt, args);
    va_end(args);
}

void cb_assert_fail(const char *expr, const char *file, int line)
{
    fprintf(stderr, "[ASSERT] %s:%d: assertion failed: %s\n", file, line, expr);
    fflush(stderr);
    abort();
}
