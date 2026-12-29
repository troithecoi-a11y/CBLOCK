#ifndef CBLOCK_WORLD_SAVE_H
#define CBLOCK_WORLD_SAVE_H

#include "core/math.h"
#include "core/types.h"
#include "world/hotbar.h"
#include "world/world.h"

#define CB_SAVE_MAGIC_0 'C'
#define CB_SAVE_MAGIC_1 'B'
#define CB_SAVE_MAGIC_2 'L'
#define CB_SAVE_MAGIC_3 'K'
#define CB_SAVE_VERSION 1U

/* After the blocks: "HBAR", the slot in hand, then the block in each slot.
 * Saves from before this lack it, and older builds never read that far, so
 * the version stays the same. */
#define CB_SAVE_HOTBAR_BYTES (4U + 1U + (u32)CB_HOTBAR_SLOTS)

#define CB_DEFAULT_SAVE_PATH "world.cblk"

typedef struct cb_save_header {
    u8  magic[4];
    u32 version;
    u32 seed;
    u32 size_x;
    u32 size_y;
    u32 size_z;
    f32 spawn_x;
    f32 spawn_y;
    f32 spawn_z;
} cb_save_header;

cb_bool cb_world_save(const cb_world *world, cb_vec3 spawn_pos,
                      const cb_hotbar *hotbar, const char *path);

/* A save with no usable hotbar gives the starting one. On failure nothing is
 * changed. */
cb_bool cb_world_load(cb_world *world, cb_vec3 *out_spawn,
                      cb_hotbar *out_hotbar, const char *path);

#endif /* CBLOCK_WORLD_SAVE_H */
