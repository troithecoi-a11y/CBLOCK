#ifndef CBLOCK_CORE_LOG_H
#define CBLOCK_CORE_LOG_H

typedef enum cb_log_level {
    CB_LOG_INFO  = 0,
    CB_LOG_WARN  = 1,
    CB_LOG_ERROR = 2
} cb_log_level;

void cb_log_set_level(cb_log_level min_level);

void cb_log_info(const char *fmt, ...);
void cb_log_warn(const char *fmt, ...);
void cb_log_error(const char *fmt, ...);

void cb_assert_fail(const char *expr, const char *file, int line);

#ifdef NDEBUG
#define CB_ASSERT(expr) ((void)0)
#else
#define CB_ASSERT(expr)                                         \
    do {                                                        \
        if (!(expr)) {                                          \
            cb_assert_fail(#expr, __FILE__, __LINE__);          \
        }                                                       \
    } while (0)
#endif

#endif /* CBLOCK_CORE_LOG_H */
