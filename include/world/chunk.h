#ifndef CBLOCK_WORLD_CHUNK_H
#define CBLOCK_WORLD_CHUNK_H

#include "core/types.h"
#include "gfx/mesh.h"

#define CB_CHUNK_X      16
#define CB_CHUNK_Y      64
#define CB_CHUNK_Z      16
#define CB_CHUNK_VOLUME (CB_CHUNK_X * CB_CHUNK_Y * CB_CHUNK_Z)

typedef struct cb_chunk {
    s32     cx;
    s32     cz;
    u8      blocks[CB_CHUNK_VOLUME];
    u8      sky_height[CB_CHUNK_X * CB_CHUNK_Z];
    cb_mesh opaque_mesh;
    cb_mesh trans_mesh;
    cb_bool dirty;
} cb_chunk;

void cb_chunk_init(cb_chunk *c, s32 cx, s32 cz);
void cb_chunk_destroy(cb_chunk *c);

u8   cb_chunk_get(const cb_chunk *c, s32 x, s32 y, s32 z);
void cb_chunk_set(cb_chunk *c, s32 x, s32 y, s32 z, u8 block_id);

void cb_chunk_recompute_skylight(cb_chunk *c);
u8   cb_chunk_get_sky_height(const cb_chunk *c, s32 x, s32 z);

#endif /* CBLOCK_WORLD_CHUNK_H */
