#include <stdlib.h>

#include "core/log.h"
#include "gfx/mesher.h"
#include "gfx/texture.h"
#include "world/block.h"

typedef struct cb_vert_buf {
    cb_vertex   *data;
    u32          count;
    u32          cap;
    cb_ps1_quad *quads;
    u32          quad_count;
    u32          quad_cap;
} cb_vert_buf;

static void cb_vbuf_init(cb_vert_buf *vb)
{
    vb->data       = NULL;
    vb->count      = 0U;
    vb->cap        = 0U;
    vb->quads      = NULL;
    vb->quad_count = 0U;
    vb->quad_cap   = 0U;
}

static void cb_vbuf_free(cb_vert_buf *vb)
{
    free(vb->data);
    free(vb->quads);
    vb->data       = NULL;
    vb->count      = 0U;
    vb->cap        = 0U;
    vb->quads      = NULL;
    vb->quad_count = 0U;
    vb->quad_cap   = 0U;
}

static cb_bool cb_vbuf_push_quad(cb_vert_buf *vb, cb_ps1_quad q)
{
    if (vb->quad_count >= vb->quad_cap) {
        u32 new_cap;
        cb_ps1_quad *next;

        new_cap = (vb->quad_cap == 0U) ? 256U : (vb->quad_cap * 2U);
        next = (cb_ps1_quad *)realloc(vb->quads, (size_t)new_cap * sizeof(cb_ps1_quad));
        if (!next) {
            cb_log_error("cb_vbuf_push_quad: out of memory");
            return CB_FALSE;
        }
        vb->quads    = next;
        vb->quad_cap = new_cap;
    }
    vb->quads[vb->quad_count++] = q;
    return CB_TRUE;
}

static cb_bool cb_vbuf_push(cb_vert_buf *vb, cb_vertex v)
{
    if (vb->count >= vb->cap) {
        u32 new_cap;
        cb_vertex *next;

        new_cap = (vb->cap == 0U) ? 1024U : (vb->cap * 2U);
        next = (cb_vertex *)realloc(vb->data, (size_t)new_cap * sizeof(cb_vertex));
        if (!next) {
            cb_log_error("cb_vbuf_push: out of memory");
            return CB_FALSE;
        }
        vb->data = next;
        vb->cap  = new_cap;
    }
    vb->data[vb->count++] = v;
    return CB_TRUE;
}

/* 6 cardinal face directions: +X, -X, +Y, -Y, +Z, -Z */
static const s32 g_face_dir[6][3] = {
    {  1,  0,  0 },
    { -1,  0,  0 },
    {  0,  1,  0 },
    {  0, -1,  0 },
    {  0,  0,  1 },
    {  0,  0, -1 }
};

/* CCW quad corner offsets for each face (0..3) */
static const f32 g_face_verts[6][4][3] = {
    /* +X */
    { {1.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f} },
    /* -X */
    { {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 1.0f}, {0.0f, 1.0f, 0.0f} },
    /* +Y */
    { {0.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f} },
    /* -Y */
    { {0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f} },
    /* +Z */
    { {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f, 1.0f} },
    /* -Z */
    { {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 0.0f} }
};

/* Directional face shading (classic crunchy contrast) */
static const f32 g_face_shade[6] = {
    0.80f, /* +X */
    0.80f, /* -X */
    1.00f, /* +Y */
    0.55f, /* -Y */
    0.70f, /* +Z */
    0.70f  /* -Z */
};

static u8 cb_mesher_sample_block(const cb_chunk *chunk,
                                 const cb_chunk_neighbors *neighbors,
                                 s32 x, s32 y, s32 z)
{
    if (y < 0 || y >= CB_CHUNK_Y) {
        return (u8)CB_BLOCK_AIR;
    }
    if (x < 0) {
        return (neighbors && neighbors->neg_x)
            ? cb_chunk_get(neighbors->neg_x, CB_CHUNK_X - 1, y, z)
            : (u8)CB_BLOCK_AIR;
    }
    if (x >= CB_CHUNK_X) {
        return (neighbors && neighbors->pos_x)
            ? cb_chunk_get(neighbors->pos_x, 0, y, z)
            : (u8)CB_BLOCK_AIR;
    }
    if (z < 0) {
        return (neighbors && neighbors->neg_z)
            ? cb_chunk_get(neighbors->neg_z, x, y, CB_CHUNK_Z - 1)
            : (u8)CB_BLOCK_AIR;
    }
    if (z >= CB_CHUNK_Z) {
        return (neighbors && neighbors->pos_z)
            ? cb_chunk_get(neighbors->pos_z, x, y, 0)
            : (u8)CB_BLOCK_AIR;
    }
    return cb_chunk_get(chunk, x, y, z);
}

static u8 cb_mesher_sample_sky_height(const cb_chunk *chunk,
                                      const cb_chunk_neighbors *neighbors,
                                      s32 x, s32 z)
{
    if (x < 0) {
        return (neighbors && neighbors->neg_x)
            ? cb_chunk_get_sky_height(neighbors->neg_x, CB_CHUNK_X - 1, z)
            : 0U;
    }
    if (x >= CB_CHUNK_X) {
        return (neighbors && neighbors->pos_x)
            ? cb_chunk_get_sky_height(neighbors->pos_x, 0, z)
            : 0U;
    }
    if (z < 0) {
        return (neighbors && neighbors->neg_z)
            ? cb_chunk_get_sky_height(neighbors->neg_z, x, CB_CHUNK_Z - 1)
            : 0U;
    }
    if (z >= CB_CHUNK_Z) {
        return (neighbors && neighbors->pos_z)
            ? cb_chunk_get_sky_height(neighbors->pos_z, x, 0)
            : 0U;
    }
    return cb_chunk_get_sky_height(chunk, x, z);
}

static void cb_emit_face(cb_vert_buf *vb, f32 wx, f32 wy, f32 wz,
                         int face, u8 tile_id, f32 light, f32 top_h)
{
    static const int tri_idx[6] = { 0, 1, 2, 0, 2, 3 };
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
    f32 uvs[4][2];
    int i;

    cb_atlas_get_uv(tile_id, &u0, &v0, &u1, &v1);
    uvs[0][0] = u0; uvs[0][1] = v1;
    uvs[1][0] = u1; uvs[1][1] = v1;
    uvs[2][0] = u1; uvs[2][1] = v0;
    uvs[3][0] = u0; uvs[3][1] = v0;

    for (i = 0; i < 6; ++i) {
        int c;
        f32 vy;
        cb_vertex v;

        c  = tri_idx[i];
        vy = g_face_verts[face][c][1];
        if (vy > 0.5f) {
            vy = top_h;
        }
        v.x     = wx + g_face_verts[face][c][0];
        v.y     = wy + vy;
        v.z     = wz + g_face_verts[face][c][2];
        v.u     = uvs[c][0];
        v.v     = uvs[c][1];
        v.light = light;
        cb_vbuf_push(vb, v);
    }
}

void cb_mesher_build_chunk(cb_chunk *chunk, const cb_chunk_neighbors *neighbors)
{
    cb_vert_buf opaque;
    cb_vert_buf trans;
    s32 x;
    s32 y;
    s32 z;
    f32 base_x;
    f32 base_z;

    if (!chunk) {
        return;
    }

    cb_chunk_recompute_skylight(chunk);
    cb_vbuf_init(&opaque);
    cb_vbuf_init(&trans);

    base_x = (f32)(chunk->cx * CB_CHUNK_X);
    base_z = (f32)(chunk->cz * CB_CHUNK_Z);

    for (y = 0; y < CB_CHUNK_Y; ++y) {
        for (z = 0; z < CB_CHUNK_Z; ++z) {
            for (x = 0; x < CB_CHUNK_X; ++x) {
                u8 id;
                const cb_block_info *info;
                cb_bool is_trans;
                cb_vert_buf *dst;
                int face;

                id = cb_chunk_get(chunk, x, y, z);
                if (id == (u8)CB_BLOCK_AIR) {
                    continue;
                }

                info     = cb_block_get_info(id);
                is_trans = cb_block_is_transparent(id);
                dst      = is_trans ? &trans : &opaque;

                for (face = 0; face < 6; ++face) {
                    s32 nx;
                    s32 ny;
                    s32 nz;
                    u8 nb;
                    cb_bool nb_trans;
                    u8 tile_id;
                    f32 sky;
                    f32 light;
                    f32 top_h;

                    nx = x + g_face_dir[face][0];
                    ny = y + g_face_dir[face][1];
                    nz = z + g_face_dir[face][2];
                    nb = cb_mesher_sample_block(chunk, neighbors, nx, ny, nz);
                    nb_trans = cb_block_is_transparent(nb);

                    if (!nb_trans) {
                        continue;
                    }
                    if (is_trans && nb == id) {
                        continue;
                    }

                    if (face == 2) {
                        tile_id = info->tile_top;
                    } else if (face == 3) {
                        tile_id = info->tile_bottom;
                    } else {
                        tile_id = info->tile_side;
                    }

                    /* Classic top-down sky shadowing (samples neighbor column across borders) */
                    sky = (ny >= (s32)cb_mesher_sample_sky_height(chunk, neighbors, nx, nz)) ? 1.0f : 0.62f;
                    light = g_face_shade[face] * sky;

                    top_h = 1.0f;
                    if (cb_block_is_liquid(id) &&
                        cb_mesher_sample_block(chunk, neighbors, x, y + 1, z) != id) {
                        top_h = 0.875f;
                    }

                    {
                        cb_ps1_quad pq;
                        s32 l_int;

                        l_int = (s32)(light * 255.0f + 0.5f);
                        if (l_int < 0) {
                            l_int = 0;
                        } else if (l_int > 255) {
                            l_int = 255;
                        }
                        pq.x     = (u8)x;
                        pq.y     = (u8)y;
                        pq.z     = (u8)z;
                        pq.face  = (u8)((u32)face | ((top_h < 0.99f) ? 0x80U : 0U));
                        pq.tile  = tile_id;
                        pq.light = (u8)l_int;
                        cb_vbuf_push_quad(dst, pq);
                    }

                    cb_emit_face(dst, base_x + (f32)x, (f32)y, base_z + (f32)z,
                                 face, tile_id, light, top_h);
                }
            }
        }
    }

    cb_mesh_upload_quads(&chunk->opaque_mesh, opaque.quads, opaque.quad_count,
                         opaque.data, opaque.count);
    cb_mesh_upload_quads(&chunk->trans_mesh, trans.quads, trans.quad_count,
                         trans.data, trans.count);
    chunk->dirty = CB_FALSE;

    cb_vbuf_free(&opaque);
    cb_vbuf_free(&trans);
}
