#include <stdlib.h>

#include "core/log.h"
#include "gfx/mesher.h"
#include "world/block.h"
#include "world/world.h"

cb_bool cb_world_init(cb_world *world, u32 seed)
{
    s32 cx;
    s32 cz;

    if (!world) {
        return CB_FALSE;
    }

    world->chunks = (cb_chunk *)calloc((size_t)CB_WORLD_CHUNK_COUNT, sizeof(cb_chunk));
    if (!world->chunks) {
        cb_log_error("cb_world_init: failed to allocate %d chunks", CB_WORLD_CHUNK_COUNT);
        world->chunk_count = 0U;
        return CB_FALSE;
    }

    world->chunk_count = (u32)CB_WORLD_CHUNK_COUNT;
    world->seed        = seed;

    for (cz = 0; cz < CB_WORLD_CHUNKS_Z; ++cz) {
        for (cx = 0; cx < CB_WORLD_CHUNKS_X; ++cx) {
            cb_chunk_init(&world->chunks[cz * CB_WORLD_CHUNKS_X + cx], cx, cz);
        }
    }

    cb_log_info("World allocated (%dx%dx%d blocks, %u chunks, seed=%u)",
                CB_WORLD_SIZE_X, CB_WORLD_SIZE_Y, CB_WORLD_SIZE_Z,
                (unsigned)world->chunk_count, (unsigned)seed);
    return CB_TRUE;
}

void cb_world_destroy(cb_world *world)
{
    u32 i;

    if (!world || !world->chunks) {
        return;
    }

    for (i = 0U; i < world->chunk_count; ++i) {
        cb_chunk_destroy(&world->chunks[i]);
    }
    free(world->chunks);
    world->chunks      = NULL;
    world->chunk_count = 0U;
}

cb_chunk *cb_world_get_chunk(cb_world *world, s32 cx, s32 cz)
{
    if (!world || !world->chunks ||
        cx < 0 || cx >= CB_WORLD_CHUNKS_X ||
        cz < 0 || cz >= CB_WORLD_CHUNKS_Z) {
        return NULL;
    }
    return &world->chunks[cz * CB_WORLD_CHUNKS_X + cx];
}

const cb_chunk *cb_world_get_chunk_const(const cb_world *world, s32 cx, s32 cz)
{
    if (!world || !world->chunks ||
        cx < 0 || cx >= CB_WORLD_CHUNKS_X ||
        cz < 0 || cz >= CB_WORLD_CHUNKS_Z) {
        return NULL;
    }
    return &world->chunks[cz * CB_WORLD_CHUNKS_X + cx];
}

cb_bool cb_world_in_bounds(s32 wx, s32 wy, s32 wz)
{
    return (wx >= 0 && wx < CB_WORLD_SIZE_X &&
            wy >= 0 && wy < CB_WORLD_SIZE_Y &&
            wz >= 0 && wz < CB_WORLD_SIZE_Z) ? CB_TRUE : CB_FALSE;
}

u8 cb_world_get_block(const cb_world *world, s32 wx, s32 wy, s32 wz)
{
    const cb_chunk *c;

    if (!world || !cb_world_in_bounds(wx, wy, wz)) {
        return (u8)CB_BLOCK_AIR;
    }
    c = cb_world_get_chunk_const(world, wx / CB_CHUNK_X, wz / CB_CHUNK_Z);
    return cb_chunk_get(c, wx % CB_CHUNK_X, wy, wz % CB_CHUNK_Z);
}

void cb_world_set_block(cb_world *world, s32 wx, s32 wy, s32 wz, u8 block_id)
{
    s32 cx;
    s32 cz;
    s32 lx;
    s32 lz;
    cb_chunk *c;
    cb_chunk *nb;

    if (!world || !cb_world_in_bounds(wx, wy, wz)) {
        return;
    }

    cx = wx / CB_CHUNK_X;
    cz = wz / CB_CHUNK_Z;
    lx = wx % CB_CHUNK_X;
    lz = wz % CB_CHUNK_Z;

    c = cb_world_get_chunk(world, cx, cz);
    if (!c || cb_chunk_get(c, lx, wy, lz) == block_id) {
        return;
    }

    cb_chunk_set(c, lx, wy, lz, block_id);

    if (lx == 0) {
        nb = cb_world_get_chunk(world, cx - 1, cz);
        if (nb) nb->dirty = CB_TRUE;
    } else if (lx == CB_CHUNK_X - 1) {
        nb = cb_world_get_chunk(world, cx + 1, cz);
        if (nb) nb->dirty = CB_TRUE;
    }

    if (lz == 0) {
        nb = cb_world_get_chunk(world, cx, cz - 1);
        if (nb) nb->dirty = CB_TRUE;
    } else if (lz == CB_CHUNK_Z - 1) {
        nb = cb_world_get_chunk(world, cx, cz + 1);
        if (nb) nb->dirty = CB_TRUE;
    }
}

u32 cb_world_rebuild_dirty(cb_world *world, u32 max_rebuilds)
{
    u32 rebuilt;
    u32 i;

    if (!world || !world->chunks) {
        return 0U;
    }

    rebuilt = 0U;
    for (i = 0U; i < world->chunk_count; ++i) {
        cb_chunk *c;

        c = &world->chunks[i];
        if (!c->dirty) {
            continue;
        }

        {
            cb_chunk_neighbors nb;

            nb.neg_x = cb_world_get_chunk_const(world, c->cx - 1, c->cz);
            nb.pos_x = cb_world_get_chunk_const(world, c->cx + 1, c->cz);
            nb.neg_z = cb_world_get_chunk_const(world, c->cx, c->cz - 1);
            nb.pos_z = cb_world_get_chunk_const(world, c->cx, c->cz + 1);
            cb_mesher_build_chunk(c, &nb);
        }

        rebuilt += 1U;
        if (max_rebuilds > 0U && rebuilt >= max_rebuilds) {
            break;
        }
    }

    return rebuilt;
}
