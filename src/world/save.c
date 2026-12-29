#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/log.h"
#include "world/save.h"

#define CB_SAVE_PATH_MAX 1024
#define CB_SAVE_SIZE_MAX 1024U    /* widest world a save may claim, in blocks */
#define CB_SAVE_SPAWN_MAX 100000.0f

static cb_bool cb_write_u32_le(FILE *fp, u32 v)
{
    u8 b[4];

    b[0] = (u8)(v & 0xFFU);
    b[1] = (u8)((v >> 8) & 0xFFU);
    b[2] = (u8)((v >> 16) & 0xFFU);
    b[3] = (u8)((v >> 24) & 0xFFU);
    return (fwrite(b, 1U, 4U, fp) == 4U) ? CB_TRUE : CB_FALSE;
}

static cb_bool cb_read_u32_le(FILE *fp, u32 *out)
{
    u8 b[4];

    if (fread(b, 1U, 4U, fp) != 4U) {
        return CB_FALSE;
    }
    *out = ((u32)b[0]) |
           ((u32)b[1] << 8) |
           ((u32)b[2] << 16) |
           ((u32)b[3] << 24);
    return CB_TRUE;
}

static cb_bool cb_write_f32_le(FILE *fp, f32 v)
{
    u32 bits;

    bits = 0U;
    memcpy(&bits, &v, sizeof(u32));
    return cb_write_u32_le(fp, bits);
}

static cb_bool cb_read_f32_le(FILE *fp, f32 *out)
{
    u32 bits;

    if (!cb_read_u32_le(fp, &bits)) {
        return CB_FALSE;
    }
    memcpy(out, &bits, sizeof(f32));
    return CB_TRUE;
}

/* False for infinities and for values that are not numbers. */
static cb_bool cb_save_spawn_ok(f32 v)
{
    return (v > -CB_SAVE_SPAWN_MAX && v < CB_SAVE_SPAWN_MAX) ? CB_TRUE : CB_FALSE;
}

static const u8 g_hotbar_tag[4] = { (u8)'H', (u8)'B', (u8)'A', (u8)'R' };

static cb_bool cb_write_hotbar(FILE *fp, const cb_hotbar *hotbar)
{
    u8 b[CB_SAVE_HOTBAR_BYTES];

    memcpy(b, g_hotbar_tag, 4U);
    b[4] = (u8)hotbar->active;
    memcpy(b + 5, hotbar->blocks, (size_t)CB_HOTBAR_SLOTS);
    return (fwrite(b, 1U, sizeof(b), fp) == sizeof(b)) ? CB_TRUE : CB_FALSE;
}

/* The starting hotbar if the file holds none, or a damaged one: that is no
 * reason to refuse the world. */
static void cb_read_hotbar(FILE *fp, cb_hotbar *out)
{
    u8 b[CB_SAVE_HOTBAR_BYTES];

    if (fread(b, 1U, sizeof(b), fp) == sizeof(b) &&
        memcmp(b, g_hotbar_tag, 4U) == 0) {
        out->active = (s32)b[4];
        memcpy(out->blocks, b + 5, (size_t)CB_HOTBAR_SLOTS);
        if (cb_hotbar_is_valid(out)) {
            return;
        }
    }
    cb_hotbar_init(out);
}

static cb_bool cb_write_world(FILE *fp, const cb_world *world, cb_vec3 spawn_pos)
{
    u8 magic[4];
    u32 ci;
    size_t bi;
    cb_bool have_run;
    u8 run_id;
    u8 run_len;

    magic[0] = (u8)CB_SAVE_MAGIC_0;
    magic[1] = (u8)CB_SAVE_MAGIC_1;
    magic[2] = (u8)CB_SAVE_MAGIC_2;
    magic[3] = (u8)CB_SAVE_MAGIC_3;

    if (fwrite(magic, 1U, 4U, fp) != 4U ||
        !cb_write_u32_le(fp, CB_SAVE_VERSION) ||
        !cb_write_u32_le(fp, world->seed) ||
        !cb_write_u32_le(fp, (u32)CB_WORLD_SIZE_X) ||
        !cb_write_u32_le(fp, (u32)CB_WORLD_SIZE_Y) ||
        !cb_write_u32_le(fp, (u32)CB_WORLD_SIZE_Z) ||
        !cb_write_f32_le(fp, spawn_pos.x) ||
        !cb_write_f32_le(fp, spawn_pos.y) ||
        !cb_write_f32_le(fp, spawn_pos.z)) {
        return CB_FALSE;
    }

    have_run = CB_FALSE;
    run_id   = 0U;
    run_len  = 0U;

    for (ci = 0U; ci < world->chunk_count; ++ci) {
        const u8 *blocks;

        blocks = world->chunks[ci].blocks;
        for (bi = 0U; bi < (size_t)CB_CHUNK_VOLUME; ++bi) {
            u8 id;

            id = blocks[bi];
            if (!have_run) {
                run_id   = id;
                run_len  = 1U;
                have_run = CB_TRUE;
            } else if (id == run_id && run_len < 255U) {
                run_len += 1U;
            } else {
                u8 pair[2];

                pair[0] = run_id;
                pair[1] = run_len;
                if (fwrite(pair, 1U, 2U, fp) != 2U) {
                    return CB_FALSE;
                }
                run_id  = id;
                run_len = 1U;
            }
        }
    }

    if (have_run) {
        u8 pair[2];

        pair[0] = run_id;
        pair[1] = run_len;
        if (fwrite(pair, 1U, 2U, fp) != 2U) {
            return CB_FALSE;
        }
    }

    return CB_TRUE;
}

cb_bool cb_world_save(const cb_world *world, cb_vec3 spawn_pos,
                      const cb_hotbar *hotbar, const char *path)
{
    FILE *fp;
    char tmp_path[CB_SAVE_PATH_MAX];
    cb_bool ok;

    if (!world || !world->chunks || !hotbar || !path ||
        strlen(path) + sizeof(".tmp") > sizeof(tmp_path)) {
        return CB_FALSE;
    }

    /* Write beside the target and rename, so a failed save keeps the old one */
    sprintf(tmp_path, "%s.tmp", path);
    fp = fopen(tmp_path, "wb");
    if (!fp) {
        cb_log_error("cb_world_save: failed to open '%s' for writing", tmp_path);
        return CB_FALSE;
    }

    ok = (cb_write_world(fp, world, spawn_pos) &&
          cb_write_hotbar(fp, hotbar)) ? CB_TRUE : CB_FALSE;
    if (fclose(fp) != 0) {
        ok = CB_FALSE;
    }
#if defined(_WIN32)
    if (ok) {
        remove(path); /* Windows rename() will not replace an existing file */
    }
#endif
    if (!ok || rename(tmp_path, path) != 0) {
        cb_log_error("cb_world_save: failed to save '%s'", path);
        remove(tmp_path);
        return CB_FALSE;
    }

    cb_log_info("Saved world to '%s'", path);
    return CB_TRUE;
}

cb_bool cb_world_load(cb_world *world, cb_vec3 *out_spawn,
                      cb_hotbar *out_hotbar, const char *path)
{
    FILE *fp;
    cb_save_header hdr;
    u32 ci;
    size_t bi;
    u32 total_expected;
    u32 total_read;
    u8 *staging;

    if (!world || !world->chunks || !path) {
        return CB_FALSE;
    }

    fp = fopen(path, "rb");
    if (!fp) {
        cb_log_warn("cb_world_load: could not open '%s'", path);
        return CB_FALSE;
    }

    if (fread(hdr.magic, 1U, 4U, fp) != 4U ||
        hdr.magic[0] != (u8)CB_SAVE_MAGIC_0 ||
        hdr.magic[1] != (u8)CB_SAVE_MAGIC_1 ||
        hdr.magic[2] != (u8)CB_SAVE_MAGIC_2 ||
        hdr.magic[3] != (u8)CB_SAVE_MAGIC_3 ||
        !cb_read_u32_le(fp, &hdr.version) ||
        !cb_read_u32_le(fp, &hdr.seed) ||
        !cb_read_u32_le(fp, &hdr.size_x) ||
        !cb_read_u32_le(fp, &hdr.size_y) ||
        !cb_read_u32_le(fp, &hdr.size_z) ||
        !cb_read_f32_le(fp, &hdr.spawn_x) ||
        !cb_read_f32_le(fp, &hdr.spawn_y) ||
        !cb_read_f32_le(fp, &hdr.spawn_z)) {
        cb_log_error("cb_world_load: invalid header in '%s'", path);
        fclose(fp);
        return CB_FALSE;
    }

    if (hdr.version != CB_SAVE_VERSION ||
        hdr.size_y != (u32)CB_WORLD_SIZE_Y ||
        (hdr.size_x % (u32)CB_CHUNK_X) != 0U ||
        (hdr.size_z % (u32)CB_CHUNK_Z) != 0U ||
        hdr.size_x < (u32)CB_WORLD_SIZE_X ||
        hdr.size_z < (u32)CB_WORLD_SIZE_Z ||
        hdr.size_x > CB_SAVE_SIZE_MAX || /* or the block count overflows */
        hdr.size_z > CB_SAVE_SIZE_MAX ||
        !cb_save_spawn_ok(hdr.spawn_x) || !cb_save_spawn_ok(hdr.spawn_y) ||
        !cb_save_spawn_ok(hdr.spawn_z)) {
        cb_log_error("cb_world_load: incompatible or damaged header in '%s'", path);
        fclose(fp);
        return CB_FALSE;
    }

    {
        u32 file_cx_count;
        u32 file_cz_count;
        u32 file_chunks;

        file_cx_count  = hdr.size_x / (u32)CB_CHUNK_X;
        file_cz_count  = hdr.size_z / (u32)CB_CHUNK_Z;
        file_chunks    = file_cx_count * file_cz_count;
        total_expected = file_chunks * (u32)CB_CHUNK_VOLUME;
        total_read     = 0U;
        ci             = 0U;
        bi             = 0U;

        /* Decode into a copy; the live world changes only if all of it reads */
        staging = (u8 *)malloc((size_t)world->chunk_count * (size_t)CB_CHUNK_VOLUME);
        if (!staging) {
            cb_log_error("cb_world_load: out of memory for '%s'", path);
            fclose(fp);
            return CB_FALSE;
        }

        while (total_read < total_expected) {
            u8 pair[2];
            u8 id;
            u32 count;
            u32 k;

            if (fread(pair, 1U, 2U, fp) != 2U) {
                cb_log_error("cb_world_load: unexpected EOF in '%s'", path);
                free(staging);
                fclose(fp);
                return CB_FALSE;
            }
            id    = pair[0];
            count = (u32)pair[1];
            if (count == 0U || total_read + count > total_expected) {
                cb_log_error("cb_world_load: corrupt RLE stream in '%s'", path);
                free(staging);
                fclose(fp);
                return CB_FALSE;
            }

            for (k = 0U; k < count; ++k) {
                u32 fcx;
                u32 fcz;

                fcx = ci % file_cx_count;
                fcz = ci / file_cx_count;
                if (fcx < (u32)CB_WORLD_CHUNKS_X && fcz < (u32)CB_WORLD_CHUNKS_Z) {
                    u32 dst_ci;

                    dst_ci = fcz * (u32)CB_WORLD_CHUNKS_X + fcx;
                    staging[(size_t)dst_ci * (size_t)CB_CHUNK_VOLUME + bi] = id;
                }
                bi += 1U;
                if (bi >= (size_t)CB_CHUNK_VOLUME) {
                    bi = 0U;
                    ci += 1U;
                }
            }
            total_read += count;
        }
    }

    if (out_hotbar) {
        cb_read_hotbar(fp, out_hotbar);
    }
    fclose(fp);

    world->seed = hdr.seed;
    for (ci = 0U; ci < world->chunk_count; ++ci) {
        memcpy(world->chunks[ci].blocks,
               staging + (size_t)ci * (size_t)CB_CHUNK_VOLUME,
               (size_t)CB_CHUNK_VOLUME);
        cb_chunk_recompute_skylight(&world->chunks[ci]);
        world->chunks[ci].dirty = CB_TRUE;
    }
    free(staging);

    if (out_spawn) {
        *out_spawn = cb_vec3_make(hdr.spawn_x, hdr.spawn_y, hdr.spawn_z);
    }

    cb_log_info("Loaded world from '%s' (seed=%u)", path, (unsigned)world->seed);
    return CB_TRUE;
}
