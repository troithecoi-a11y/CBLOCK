#ifndef CBLOCK_WORLD_WORLD_H
#define CBLOCK_WORLD_WORLD_H

#include "core/types.h"
#include "world/chunk.h"

/* 8x8 chunks (128x64x128 = 1.0 MB voxel array) to fit PlayStation 1 2 MB Main RAM */
#define CB_WORLD_CHUNKS_X    8
#define CB_WORLD_CHUNKS_Z    8
#define CB_WORLD_CHUNK_COUNT (CB_WORLD_CHUNKS_X * CB_WORLD_CHUNKS_Z)

#define CB_WORLD_SIZE_X      (CB_WORLD_CHUNKS_X * CB_CHUNK_X)
#define CB_WORLD_SIZE_Y      CB_CHUNK_Y
#define CB_WORLD_SIZE_Z      (CB_WORLD_CHUNKS_Z * CB_CHUNK_Z)

typedef struct cb_world {
    cb_chunk *chunks;
    u32       chunk_count;
    u32       seed;
} cb_world;

cb_bool         cb_world_init(cb_world *world, u32 seed);
void            cb_world_destroy(cb_world *world);

cb_chunk       *cb_world_get_chunk(cb_world *world, s32 cx, s32 cz);
const cb_chunk *cb_world_get_chunk_const(const cb_world *world, s32 cx, s32 cz);

cb_bool         cb_world_in_bounds(s32 wx, s32 wy, s32 wz);
u8              cb_world_get_block(const cb_world *world, s32 wx, s32 wy, s32 wz);
void            cb_world_set_block(cb_world *world, s32 wx, s32 wy, s32 wz, u8 block_id);

/* Rebuild up to max_rebuilds dirty chunk meshes (0 = rebuild all dirty chunks). */
u32             cb_world_rebuild_dirty(cb_world *world, u32 max_rebuilds);

#endif /* CBLOCK_WORLD_WORLD_H */
