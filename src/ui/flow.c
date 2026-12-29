#include "ui/flow.h"

void cb_ui_open(cb_ui_flow *f, cb_ui_screen next)
{
    f->return_to = f->screen;
    f->screen    = next;
}

void cb_ui_back(cb_ui_flow *f, cb_bool world_loaded)
{
    if (f->screen == CB_UI_TITLE) {
        if (world_loaded) {
            f->screen = CB_UI_PLAYING;
        }
    } else if (f->screen == CB_UI_PAUSE) {
        f->screen = CB_UI_PLAYING;
    } else if (f->screen != CB_UI_PLAYING) {
        f->screen = f->return_to;
    }
}

void cb_ui_start(cb_ui_flow *f)
{
    if (f->screen == CB_UI_PLAYING) {
        f->screen = CB_UI_PAUSE;
    } else if (f->screen == CB_UI_PAUSE) {
        f->screen = CB_UI_PLAYING;
    }
}

cb_bool cb_ui_pad_check(cb_ui_flow *f, cb_bool connected)
{
    if (connected || f->screen != CB_UI_PLAYING) {
        return CB_FALSE;
    }
    f->screen = CB_UI_PAUSE;
    return CB_TRUE;
}
