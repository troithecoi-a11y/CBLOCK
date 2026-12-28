#ifndef CBLOCK_UI_CARD_H
#define CBLOCK_UI_CARD_H

#include "core/types.h"
#include "ui/icons.h"
#include "world/slot.h"

/* Which buttons do something on the highlighted memory card slot. */
s32 cb_card_hints(cb_bool occupied, cb_bool world_loaded, cb_bool confirm_pending,
                  cb_hint out[CB_HINT_MAX]);
cb_slot_action cb_card_action(cb_bool cross, cb_bool triangle, cb_bool square,
                              cb_bool occupied, cb_bool world_loaded);

#endif /* CBLOCK_UI_CARD_H */
