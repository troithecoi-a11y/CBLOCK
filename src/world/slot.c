#include <errno.h>
#include <stdio.h>

#include "world/block.h"
#include "world/save.h"
#include "world/slot.h"
#include "world/worldgen.h"

static cb_vec3 cb_find_spawn_point(const cb_world *world)
{
    s32 sx;
    s32 sz;
    s32 y;

    sx = CB_WORLD_SIZE_X / 2;
    sz = CB_WORLD_SIZE_Z / 2;

    for (y = CB_WORLD_SIZE_Y - 2; y >= 1; --y) {
        if (cb_block_is_solid(cb_world_get_block(world, sx, y, sz))) {
            return cb_vec3_make((f32)sx + 0.5f, (f32)(y + 1) + 0.05f, (f32)sz + 0.5f);
        }
    }
    return cb_vec3_make((f32)sx + 0.5f, (f32)(CB_SEA_LEVEL + 4), (f32)sz + 0.5f);
}

/* Only a missing file counts as empty; anything else may hold a world. */
static cb_bool cb_slot_is_empty(const char *path)
{
    FILE *fp;

    errno = 0;
    fp = fopen(path, "rb");
    if (fp) {
        fclose(fp);
        return CB_FALSE;
    }
    return (errno == ENOENT) ? CB_TRUE : CB_FALSE;
}

cb_slot_result cb_world_open_slot(cb_world *world, const char *path,
                                  cb_bool force_new, u32 seed,
                                  cb_vec3 *out_spawn)
{
    if (!force_new) {
        if (cb_world_load(world, out_spawn, path)) {
            return CB_SLOT_LOADED;
        }
        if (!cb_slot_is_empty(path)) {
            return CB_SLOT_UNREADABLE;
        }
    }
    world->seed = seed;
    cb_worldgen_generate(world);
    *out_spawn = cb_find_spawn_point(world);
    return cb_world_save(world, *out_spawn, path) ? CB_SLOT_CREATED
                                                  : CB_SLOT_CREATED_UNSAVED;
}

cb_bool cb_slot_save(const cb_world *world, cb_vec3 pos, const char *path,
                     s32 slot, s32 *playing_slot)
{
    if (!cb_world_save(world, pos, path)) {
        return CB_FALSE;
    }
    *playing_slot = slot;
    return CB_TRUE;
}

cb_bool cb_slot_quit(const cb_world *world, cb_vec3 pos, const char *path,
                     cb_bool *warned, cb_bool *saved)
{
    *saved = cb_world_save(world, pos, path);
    if (*saved || *warned) {
        return CB_TRUE;
    }
    *warned = CB_TRUE;
    return CB_FALSE;
}

cb_bool cb_slot_is_occupied(const char *path)
{
    return cb_slot_is_empty(path) ? CB_FALSE : CB_TRUE;
}

void cb_slot_confirm_clear(cb_slot_confirm *c)
{
    c->action = CB_SLOT_ACTION_NONE;
    c->slot   = 0;
}

cb_bool cb_slot_confirm_press(cb_slot_confirm *c, cb_slot_action action, s32 slot,
                              cb_bool occupied, s32 playing_slot)
{
    cb_bool destructive;

    if (action == CB_SLOT_ACTION_SAVE) {
        /* Saving over the world being played is the normal case */
        destructive = (occupied && slot != playing_slot) ? CB_TRUE : CB_FALSE;
    } else {
        destructive = (playing_slot >= 0 ||
                       (action == CB_SLOT_ACTION_NEW && occupied)) ? CB_TRUE : CB_FALSE;
    }

    if (!destructive || (c->action == action && c->slot == slot)) {
        cb_slot_confirm_clear(c);
        return CB_TRUE;
    }
    c->action = action;
    c->slot   = slot;
    return CB_FALSE;
}
