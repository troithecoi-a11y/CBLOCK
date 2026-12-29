#include <errno.h>
#include <stdio.h>
#include <time.h>

#include "world/block.h"
#include "world/save.h"
#include "world/slot.h"
#include "world/worldgen.h"

u32 cb_world_new_seed(void)
{
    static u32 calls = 0U;
    u32 x;

    /* Wall clock for launch to launch, a counter for calls within a second.
     * Each step is reversible, so different inputs stay different. */
    calls += 1U;
    x  = (u32)time(NULL) * 2654435761U + (u32)clock() * 40503U + calls;
    x ^= x >> 16;
    x *= 0x7FEB352DU;
    x ^= x >> 15;
    return x;
}

/* Feet position on top of the column, if that is not under water. */
static cb_bool cb_dry_spawn(const cb_world *world, s32 sx, s32 sz, cb_vec3 *out)
{
    s32 y;

    for (y = CB_WORLD_SIZE_Y - 2; y >= 1; --y) {
        if (cb_block_is_solid(cb_world_get_block(world, sx, y, sz))) {
            if (cb_world_get_block(world, sx, y + 1, sz) == (u8)CB_BLOCK_WATER) {
                return CB_FALSE;
            }
            *out = cb_vec3_make((f32)sx + 0.5f, (f32)(y + 1) + 0.05f, (f32)sz + 0.5f);
            return CB_TRUE;
        }
    }
    return CB_FALSE;
}

/* The dry column nearest the middle of the map. */
static cb_vec3 cb_find_spawn_point(const cb_world *world)
{
    const s32 mx = CB_WORLD_SIZE_X / 2;
    const s32 mz = CB_WORLD_SIZE_Z / 2;
    cb_vec3 spawn;
    s32 r;
    s32 dx;
    s32 dz;

    for (r = 0; r < CB_WORLD_SIZE_X / 2; ++r) {
        for (dz = -r; dz <= r; ++dz) {
            for (dx = -r; dx <= r; ++dx) {
                if ((dx == -r || dx == r || dz == -r || dz == r) &&
                    cb_dry_spawn(world, mx + dx, mz + dz, &spawn)) {
                    return spawn;
                }
            }
        }
    }
    /* All sea: start above the surface */
    return cb_vec3_make((f32)mx + 0.5f, (f32)(CB_SEA_LEVEL + 4), (f32)mz + 0.5f);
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
                                  cb_vec3 *out_spawn, cb_hotbar *out_hotbar)
{
    if (!force_new) {
        if (cb_world_load(world, out_spawn, out_hotbar, path)) {
            return CB_SLOT_LOADED;
        }
        if (!cb_slot_is_empty(path)) {
            return CB_SLOT_UNREADABLE;
        }
    }
    world->seed = seed;
    cb_worldgen_generate(world);
    *out_spawn = cb_find_spawn_point(world);
    cb_hotbar_init(out_hotbar);
    return cb_world_save(world, *out_spawn, out_hotbar, path)
               ? CB_SLOT_CREATED
               : CB_SLOT_CREATED_UNSAVED;
}

cb_bool cb_slot_save(const cb_world *world, cb_vec3 pos,
                     const cb_hotbar *hotbar, const char *path, s32 slot,
                     s32 *playing_slot)
{
    if (!cb_world_save(world, pos, hotbar, path)) {
        return CB_FALSE;
    }
    *playing_slot = slot;
    return CB_TRUE;
}

cb_bool cb_slot_quit(const cb_world *world, cb_vec3 pos,
                     const cb_hotbar *hotbar, const char *path,
                     cb_bool *warned, cb_bool *saved)
{
    *saved = cb_world_save(world, pos, hotbar, path);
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
