#ifndef CBLOCK_WORLD_SLOT_H
#define CBLOCK_WORLD_SLOT_H

#include "core/math.h"
#include "core/types.h"
#include "world/hotbar.h"
#include "world/world.h"

typedef enum cb_slot_result {
    CB_SLOT_LOADED = 0, /* existing save read into the world */
    CB_SLOT_CREATED,    /* new world generated and saved to the slot */
    CB_SLOT_UNREADABLE, /* save exists but cannot be read; nothing changed */
    CB_SLOT_CREATED_UNSAVED /* new world is in memory but could not be saved */
} cb_slot_result;

/* A different seed on every call, and from one launch to the next. */
u32 cb_world_new_seed(void);

/* Load the save at path, or generate a new world from seed when there is no
 * file there (or force_new is set). */
cb_slot_result cb_world_open_slot(cb_world *world, const char *path,
                                  cb_bool force_new, u32 seed,
                                  cb_vec3 *out_spawn, cb_hotbar *out_hotbar);

/* Save into a slot; *playing_slot moves to it only if the save worked. */
cb_bool cb_slot_save(const cb_world *world, cb_vec3 pos,
                     const cb_hotbar *hotbar, const char *path, s32 slot,
                     s32 *playing_slot);

/* Save on the way out. Returns CB_FALSE once if the save fails, setting
 * *warned; with *warned already set the player may leave anyway. */
cb_bool cb_slot_quit(const cb_world *world, cb_vec3 pos,
                     const cb_hotbar *hotbar, const char *path,
                     cb_bool *warned, cb_bool *saved);

/* A save file (readable or not) is present at path. */
cb_bool cb_slot_is_occupied(const char *path);

/* Press-again-to-confirm for actions that destroy work. */
typedef enum cb_slot_action {
    CB_SLOT_ACTION_NONE = 0,
    CB_SLOT_ACTION_LOAD,
    CB_SLOT_ACTION_NEW,
    CB_SLOT_ACTION_SAVE
} cb_slot_action;

typedef struct cb_slot_confirm {
    cb_slot_action action; /* NONE when nothing is waiting */
    s32            slot;
} cb_slot_confirm;

void cb_slot_confirm_clear(cb_slot_confirm *c);

/* playing_slot is the slot of the game in progress, or -1 if there is none.
 * Returns CB_TRUE if the action should run now, CB_FALSE if it now waits for
 * the same button on the same slot to be pressed again. */
cb_bool cb_slot_confirm_press(cb_slot_confirm *c, cb_slot_action action, s32 slot,
                              cb_bool occupied, s32 playing_slot);

#endif /* CBLOCK_WORLD_SLOT_H */
