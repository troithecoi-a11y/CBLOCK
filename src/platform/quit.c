#include <signal.h>

#include "platform/quit.h"

static volatile sig_atomic_t g_quit = 0;

static void cb_quit_on_signal(int number)
{
    g_quit = 1;
    signal(number, SIG_DFL); /* in case the game is stuck */
}

void cb_quit_install(void)
{
    g_quit = 0;
    signal(SIGINT, cb_quit_on_signal);
    signal(SIGTERM, cb_quit_on_signal);
}

cb_bool cb_quit_requested(void)
{
    return g_quit ? CB_TRUE : CB_FALSE;
}
