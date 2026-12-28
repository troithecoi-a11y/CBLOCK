#ifndef CBLOCK_WORLD_SAVE_H
#define CBLOCK_WORLD_SAVE_H

#include "core/math.h"
#include "core/types.h"
#include "world/world.h"

#define CB_SAVE_MAGIC_0 'C'
#define CB_SAVE_MAGIC_1 'B'
#define CB_SAVE_MAGIC_2 'L'
#define CB_SAVE_MAGIC_3 'K'
#define CB_SAVE_VERSION 1U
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

cb_bool cb_world_save(const cb_world *world, cb_vec3 spawn_pos, const char *path);
cb_bool cb_world_load(cb_world *world, cb_vec3 *out_spawn, const char *path);

#endif /* CBLOCK_WORLD_SAVE_H */
