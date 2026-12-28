#include "ui/card.h"

static s32 cb_add_hint(cb_hint *out, s32 n, cb_ps1_icon icon, const char *label)
{
    out[n].icon  = icon;
    out[n].label = label;
    return n + 1;
}

s32 cb_card_hints(cb_bool occupied, cb_bool world_loaded, cb_bool confirm_pending,
                  cb_hint out[CB_HINT_MAX])
{
    s32 n;

    n = cb_add_hint(out, 0, CB_PS1_ICON_CROSS, occupied ? "LOAD" : "NEW WORLD");
    if (occupied) {
        n = cb_add_hint(out, n, CB_PS1_ICON_TRIANGLE, "NEW WORLD");
    }
    if (world_loaded) {
        n = cb_add_hint(out, n, CB_PS1_ICON_SQUARE, "SAVE");
    }
    return cb_add_hint(out, n, CB_PS1_ICON_CIRCLE, confirm_pending ? "CANCEL" : "BACK");
}

cb_slot_action cb_card_action(cb_bool cross, cb_bool triangle, cb_bool square,
                              cb_bool occupied, cb_bool world_loaded)
{
    if (triangle && occupied) {
        return CB_SLOT_ACTION_NEW;
    }
    if (cross) {
        return CB_SLOT_ACTION_LOAD;
    }
    if (square && world_loaded) {
        return CB_SLOT_ACTION_SAVE;
    }
    return CB_SLOT_ACTION_NONE;
}
