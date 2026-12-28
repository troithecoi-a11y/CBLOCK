#include <string.h>

#include "world/block.h"
#include "world/worldgen.h"

s32 cb_worldgen_height(const cb_noise *noise, s32 wx, s32 wz)
{
    f32 base;
    f32 detail;
    s32 h;

    base   = cb_noise_fbm_2d(noise, (f32)wx * 0.011f, (f32)wz * 0.011f, 4, 2.0f, 0.5f);
    detail = cb_noise_fbm_2d(noise, (f32)wx * 0.032f + 13.7f, (f32)wz * 0.032f - 9.3f, 2, 2.0f, 0.5f);

    h = (s32)(31.0f + base * 18.0f + detail * 4.5f);
    if (h < 12) {
        h = 12;
    } else if (h > CB_WORLD_SIZE_Y - 12) {
        h = CB_WORLD_SIZE_Y - 12;
    }
    return h;
}

static void cb_place_oak_tree(cb_world *world, cb_rng *rng, s32 wx, s32 base_y, s32 wz)
{
    s32 trunk_h;
    s32 top_y;
    s32 dy;
    s32 dx;
    s32 dz;

    trunk_h = 4 + (s32)(cb_rand_u32(rng) % 2U);
    top_y   = base_y + trunk_h;

    /* Classic 2-tier leaf canopy */
    for (dy = top_y - 2; dy <= top_y + 1; ++dy) {
        s32 radius;

        radius = (dy <= top_y - 1) ? 2 : 1;
        for (dz = -radius; dz <= radius; ++dz) {
            for (dx = -radius; dx <= radius; ++dx) {
                s32 adx;
                s32 adz;

                adx = (dx < 0) ? -dx : dx;
                adz = (dz < 0) ? -dz : dz;

                if (dy == top_y + 1 && (adx + adz) > 1) {
                    continue;
                }
                if (adx == radius && adz == radius &&
                    (dy == top_y || (cb_rand_u32(rng) & 1U) == 0U)) {
                    continue;
                }
                if (cb_world_get_block(world, wx + dx, dy, wz + dz) == (u8)CB_BLOCK_AIR) {
                    cb_world_set_block(world, wx + dx, dy, wz + dz, (u8)CB_BLOCK_OAK_LEAVES);
                }
            }
        }
    }

    /* Oak log trunk */
    for (dy = 1; dy <= trunk_h; ++dy) {
        cb_world_set_block(world, wx, base_y + dy, wz, (u8)CB_BLOCK_OAK_LOG);
    }
}

void cb_worldgen_generate(cb_world *world)
{
    cb_noise height_noise;
    cb_noise cave_noise;
    cb_rng rng;
    s32 wx;
    s32 wz;
    u32 i;

    if (!world || !world->chunks) {
        return;
    }

    /* Generation only writes up to the surface and water line, so clear first */
    for (i = 0U; i < world->chunk_count; ++i) {
        memset(world->chunks[i].blocks, CB_BLOCK_AIR, sizeof(world->chunks[i].blocks));
    }

    cb_noise_init(&height_noise, world->seed);
    cb_noise_init(&cave_noise, world->seed ^ 0xCAFEBABEU);
    cb_rand_seed(&rng, world->seed ^ 0x51A7F3U);

    for (wz = 0; wz < CB_WORLD_SIZE_Z; ++wz) {
        for (wx = 0; wx < CB_WORLD_SIZE_X; ++wx) {
            s32 surface_y;
            s32 y;

            surface_y = cb_worldgen_height(&height_noise, wx, wz);
            for (y = 0; y <= surface_y; ++y) {
                u8 id;

                if (y == 0) {
                    id = (u8)CB_BLOCK_BEDROCK;
                } else if (y < surface_y - 3) {
                    id = (u8)CB_BLOCK_STONE;
                } else if (surface_y <= CB_SEA_LEVEL + 1) {
                    if (surface_y < CB_SEA_LEVEL - 4 && y == surface_y) {
                        id = (u8)CB_BLOCK_GRAVEL;
                    } else {
                        id = (u8)CB_BLOCK_SAND;
                    }
                } else if (y < surface_y) {
                    id = (u8)CB_BLOCK_DIRT;
                } else {
                    id = (u8)CB_BLOCK_GRASS;
                }

                /* Carve 3D noise caves beneath dry land, preserving bedrock & ocean floors */
                if (y >= 2 && y <= surface_y - 4 && surface_y > CB_SEA_LEVEL) {
                    f32 cv;

                    cv = cb_noise_3d(&cave_noise,
                                     (f32)wx * 0.065f,
                                     (f32)y  * 0.095f,
                                     (f32)wz * 0.065f);
                    if (cv > 0.42f) {
                        id = (u8)CB_BLOCK_AIR;
                    }
                }

                cb_world_set_block(world, wx, y, wz, id);
            }

            /* Flood depressions below sea level with water */
            for (y = surface_y + 1; y <= CB_SEA_LEVEL; ++y) {
                cb_world_set_block(world, wx, y, wz, (u8)CB_BLOCK_WATER);
            }
        }
    }

    /* Scatter Classic oak trees on grass above sea level */
    for (wz = 4; wz < CB_WORLD_SIZE_Z - 4; wz += 4) {
        for (wx = 4; wx < CB_WORLD_SIZE_X - 4; wx += 4) {
            s32 tx;
            s32 tz;
            s32 sy;

            if (cb_rand_f32(&rng) > 0.16f) {
                continue;
            }
            tx = wx + (s32)(cb_rand_u32(&rng) % 3U) - 1;
            tz = wz + (s32)(cb_rand_u32(&rng) % 3U) - 1;
            sy = cb_worldgen_height(&height_noise, tx, tz);
            if (sy > CB_SEA_LEVEL + 1 && sy < CB_WORLD_SIZE_Y - 8 &&
                cb_world_get_block(world, tx, sy, tz) == (u8)CB_BLOCK_GRASS) {
                cb_place_oak_tree(world, &rng, tx, sy, tz);
            }
        }
    }

    /* Precompute top-down skylight heightmaps across all chunks before meshing */
    for (i = 0U; i < world->chunk_count; ++i) {
        cb_chunk_recompute_skylight(&world->chunks[i]);
        world->chunks[i].dirty = CB_TRUE;
    }
}
