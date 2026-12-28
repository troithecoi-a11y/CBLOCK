#include <string.h>

#include "world/block.h"
#include "world/chunk.h"

static size_t cb_chunk_index(s32 x, s32 y, s32 z)
{
    return (size_t)((y * CB_CHUNK_Z + z) * CB_CHUNK_X + x);
}

void cb_chunk_init(cb_chunk *c, s32 cx, s32 cz)
{
    if (!c) {
        return;
    }
    memset(c, 0, sizeof(cb_chunk));
    c->cx    = cx;
    c->cz    = cz;
    c->dirty = CB_TRUE;
}

void cb_chunk_destroy(cb_chunk *c)
{
    if (!c) {
        return;
    }
    cb_mesh_destroy(&c->opaque_mesh);
    cb_mesh_destroy(&c->trans_mesh);
}

u8 cb_chunk_get(const cb_chunk *c, s32 x, s32 y, s32 z)
{
    if (!c ||
        x < 0 || x >= CB_CHUNK_X ||
        y < 0 || y >= CB_CHUNK_Y ||
        z < 0 || z >= CB_CHUNK_Z) {
        return (u8)CB_BLOCK_AIR;
    }
    return c->blocks[cb_chunk_index(x, y, z)];
}

void cb_chunk_set(cb_chunk *c, s32 x, s32 y, s32 z, u8 block_id)
{
    size_t idx;

    if (!c ||
        x < 0 || x >= CB_CHUNK_X ||
        y < 0 || y >= CB_CHUNK_Y ||
        z < 0 || z >= CB_CHUNK_Z) {
        return;
    }
    idx = cb_chunk_index(x, y, z);
    if (c->blocks[idx] != block_id) {
        c->blocks[idx] = block_id;
        c->dirty = CB_TRUE;
    }
}

void cb_chunk_recompute_skylight(cb_chunk *c)
{
    s32 x;
    s32 y;
    s32 z;

    if (!c) {
        return;
    }

    for (z = 0; z < CB_CHUNK_Z; ++z) {
        for (x = 0; x < CB_CHUNK_X; ++x) {
            u8 top_y;

            top_y = 0U;
            for (y = CB_CHUNK_Y - 1; y >= 0; --y) {
                u8 id;

                id = c->blocks[cb_chunk_index(x, y, z)];
                if (!cb_block_is_transparent(id)) {
                    top_y = (u8)(y + 1);
                    break;
                }
            }
            c->sky_height[z * CB_CHUNK_X + x] = top_y;
        }
    }
}

u8 cb_chunk_get_sky_height(const cb_chunk *c, s32 x, s32 z)
{
    if (!c || x < 0 || x >= CB_CHUNK_X || z < 0 || z >= CB_CHUNK_Z) {
        return 0U;
    }
    return c->sky_height[z * CB_CHUNK_X + x];
}
