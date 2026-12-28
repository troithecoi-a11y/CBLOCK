#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "cb_gl.h"
#include "core/log.h"
#include "core/ps1_limits.h"
#include "gfx/renderer.h"

#define CB_OT_MAX_BUCKETS 256U

static cb_bool cb_chunk_in_fog_range(const cb_renderer *r,
                                     const cb_chunk *c,
                                     cb_vec3 cam_pos)
{
    f32 cx;
    f32 cz;
    f32 dx;
    f32 dz;
    f32 max_d;

    cx    = (f32)(c->cx * CB_CHUNK_X) + ((f32)CB_CHUNK_X * 0.5f);
    cz    = (f32)(c->cz * CB_CHUNK_Z) + ((f32)CB_CHUNK_Z * 0.5f);
    dx    = cx - cam_pos.x;
    dz    = cz - cam_pos.z;
    max_d = r->fog_end + 18.0f;
    return ((dx * dx + dz * dz) <= (max_d * max_d)) ? CB_TRUE : CB_FALSE;
}

static cb_bool cb_chunk_in_frustum(const cb_frustum *frustum, const cb_chunk *c);

static void cb_renderer_init_outline(cb_renderer *r)
{
    static const f32 e0 = -0.004f;
    static const f32 e1 =  1.004f;
    f32 verts[72];
    GLuint vao;
    GLuint vbo;
    int idx;

    /* 12 edges of an expanded unit cube (24 vertices * 3 floats) */
    idx = 0;
    /* Bottom square */
    verts[idx++] = e0; verts[idx++] = e0; verts[idx++] = e0;
    verts[idx++] = e1; verts[idx++] = e0; verts[idx++] = e0;
    verts[idx++] = e1; verts[idx++] = e0; verts[idx++] = e0;
    verts[idx++] = e1; verts[idx++] = e0; verts[idx++] = e1;
    verts[idx++] = e1; verts[idx++] = e0; verts[idx++] = e1;
    verts[idx++] = e0; verts[idx++] = e0; verts[idx++] = e1;
    verts[idx++] = e0; verts[idx++] = e0; verts[idx++] = e1;
    verts[idx++] = e0; verts[idx++] = e0; verts[idx++] = e0;
    /* Top square */
    verts[idx++] = e0; verts[idx++] = e1; verts[idx++] = e0;
    verts[idx++] = e1; verts[idx++] = e1; verts[idx++] = e0;
    verts[idx++] = e1; verts[idx++] = e1; verts[idx++] = e0;
    verts[idx++] = e1; verts[idx++] = e1; verts[idx++] = e1;
    verts[idx++] = e1; verts[idx++] = e1; verts[idx++] = e1;
    verts[idx++] = e0; verts[idx++] = e1; verts[idx++] = e1;
    verts[idx++] = e0; verts[idx++] = e1; verts[idx++] = e1;
    verts[idx++] = e0; verts[idx++] = e1; verts[idx++] = e0;
    /* Vertical pillars */
    verts[idx++] = e0; verts[idx++] = e0; verts[idx++] = e0;
    verts[idx++] = e0; verts[idx++] = e1; verts[idx++] = e0;
    verts[idx++] = e1; verts[idx++] = e0; verts[idx++] = e0;
    verts[idx++] = e1; verts[idx++] = e1; verts[idx++] = e0;
    verts[idx++] = e1; verts[idx++] = e0; verts[idx++] = e1;
    verts[idx++] = e1; verts[idx++] = e1; verts[idx++] = e1;
    verts[idx++] = e0; verts[idx++] = e0; verts[idx++] = e1;
    verts[idx++] = e0; verts[idx++] = e1; verts[idx++] = e1;

    vao = 0U;
    vbo = 0U;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof(verts), verts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, (GLsizei)(3 * sizeof(f32)), (const void *)0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    r->outline_vao = (u32)vao;
    r->outline_vbo = (u32)vbo;
}

static void cb_renderer_destroy_fbo(cb_renderer *r)
{
    GLuint id;

    if (r->fbo_depth_rbo != 0U) {
        id = (GLuint)r->fbo_depth_rbo;
        glDeleteRenderbuffers(1, &id);
        r->fbo_depth_rbo = 0U;
    }
    if (r->fbo_color_tex != 0U) {
        id = (GLuint)r->fbo_color_tex;
        glDeleteTextures(1, &id);
        r->fbo_color_tex = 0U;
    }
    if (r->fbo != 0U) {
        id = (GLuint)r->fbo;
        glDeleteFramebuffers(1, &id);
        r->fbo = 0U;
    }
    r->fbo_w = 0;
    r->fbo_h = 0;
}

static cb_bool cb_renderer_ensure_fbo(cb_renderer *r, s32 target_w, s32 target_h)
{
    GLuint fbo;
    GLuint tex;
    GLuint rbo;
    GLenum status;

    if (!r || target_w <= 0 || target_h <= 0) {
        return CB_FALSE;
    }
    if (r->fbo != 0U && r->fbo_w == target_w && r->fbo_h == target_h) {
        return CB_TRUE;
    }

    cb_renderer_destroy_fbo(r);

    fbo = 0U;
    tex = 0U;
    rbo = 0U;
    glGenFramebuffers(1, &fbo);
    glGenTextures(1, &tex);
    glGenRenderbuffers(1, &rbo);

    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)target_w, (GLsizei)target_h,
                 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24,
                          (GLsizei)target_w, (GLsizei)target_h);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, tex, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                              GL_RENDERBUFFER, rbo);
    status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    if (status != GL_FRAMEBUFFER_COMPLETE) {
        cb_log_error("cb_renderer_ensure_fbo: framebuffer incomplete (0x%x)", (unsigned)status);
        glDeleteRenderbuffers(1, &rbo);
        glDeleteTextures(1, &tex);
        glDeleteFramebuffers(1, &fbo);
        return CB_FALSE;
    }

    r->fbo           = (u32)fbo;
    r->fbo_color_tex = (u32)tex;
    r->fbo_depth_rbo = (u32)rbo;
    r->fbo_w         = target_w;
    r->fbo_h         = target_h;
    return CB_TRUE;
}

void cb_renderer_calc_4x3_viewport(s32 win_w, s32 win_h,
                                   s32 *out_x, s32 *out_y,
                                   s32 *out_w, s32 *out_h)
{
    s32 vp_w;
    s32 vp_h;
    s32 vp_x;
    s32 vp_y;

    if (win_w <= 0 || win_h <= 0) {
        vp_x = 0;
        vp_y = 0;
        vp_w = 0;
        vp_h = 0;
    } else if (win_w * 3 > win_h * 4) {
        /* Widescreen window: pillarbox left/right to exact 4:3 */
        vp_h = win_h;
        vp_w = (win_h * 4) / 3;
        vp_x = (win_w - vp_w) / 2;
        vp_y = 0;
    } else {
        /* Tall window: letterbox top/bottom to exact 4:3 */
        vp_w = win_w;
        vp_h = (win_w * 3) / 4;
        vp_x = 0;
        vp_y = (win_h - vp_h) / 2;
    }

    if (out_x) { *out_x = vp_x; }
    if (out_y) { *out_y = vp_y; }
    if (out_w) { *out_w = vp_w; }
    if (out_h) { *out_h = vp_h; }
}

static void cb_renderer_get_low_res(const cb_renderer *r, s32 *out_w, s32 *out_h)
{
    if (!r || r->retro_mode == CB_RETRO_OFF) {
        *out_w = 0;
        *out_h = 0;
        return;
    }
    if (r->retro_mode == CB_RETRO_EXTREME) {
        *out_w = 256;
        *out_h = 192;
        return;
    }
    if (r->retro_mode == CB_RETRO_CRUNCH) {
        *out_w = 320;
        *out_h = 240;
        return;
    }
    *out_w = 360;
    *out_h = 270;
}

cb_bool cb_renderer_init(cb_renderer *r)
{
    GLuint crt_vao;

    if (!r) {
        return CB_FALSE;
    }

    r->outline_vao   = 0U;
    r->outline_vbo   = 0U;
    r->crt_vao       = 0U;
    r->fbo           = 0U;
    r->fbo_color_tex = 0U;
    r->fbo_depth_rbo = 0U;
    r->fbo_w         = 0;
    r->fbo_h         = 0;
    r->ot_verts      = NULL;
    r->ot_vert_cap   = 0U;
    r->ot_buckets    = NULL;
    r->ot_quad_cap   = 0U;
    r->sky_color           = cb_vec3_make(0.50f, 0.60f, 0.70f);
    r->fog_start           = 10.0f;
    r->fog_end             = 28.0f;
    r->retro_mode          = CB_RETRO_CRUNCH;
    r->last_frame_tris     = 0U;
    r->last_frame_max_tris = 0U;
    r->last_ram_bytes      = 0U;
    r->last_vram_bytes     = 0U;
    cb_mesh_init(&r->ot_mesh);

    if (!cb_shader_load_files(&r->world_shader,
                              "assets/shaders/world.vert",
                              "assets/shaders/world.frag")) {
        cb_log_error("cb_renderer_init: failed to load world shaders");
        return CB_FALSE;
    }

    if (!cb_shader_load_files(&r->line_shader,
                              "assets/shaders/line.vert",
                              "assets/shaders/line.frag")) {
        cb_log_error("cb_renderer_init: failed to load line shaders");
        cb_shader_destroy(&r->world_shader);
        return CB_FALSE;
    }

    if (!cb_shader_load_files(&r->crt_shader,
                              "assets/shaders/crt.vert",
                              "assets/shaders/crt.frag")) {
        cb_log_error("cb_renderer_init: failed to load CRT shaders");
        cb_shader_destroy(&r->line_shader);
        cb_shader_destroy(&r->world_shader);
        return CB_FALSE;
    }

    if (!cb_texture_load_png(&r->atlas, "assets/textures/atlas.png")) {
        cb_log_error("cb_renderer_init: failed to load texture atlas");
        cb_shader_destroy(&r->crt_shader);
        cb_shader_destroy(&r->line_shader);
        cb_shader_destroy(&r->world_shader);
        return CB_FALSE;
    }

    cb_renderer_init_outline(r);

    crt_vao = 0U;
    glGenVertexArrays(1, &crt_vao);
    r->crt_vao = (u32)crt_vao;

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    return CB_TRUE;
}

void cb_renderer_destroy(cb_renderer *r)
{
    GLuint id;

    if (!r) {
        return;
    }
    if (r->outline_vbo != 0U) {
        id = (GLuint)r->outline_vbo;
        glDeleteBuffers(1, &id);
        r->outline_vbo = 0U;
    }
    if (r->outline_vao != 0U) {
        id = (GLuint)r->outline_vao;
        glDeleteVertexArrays(1, &id);
        r->outline_vao = 0U;
    }
    if (r->crt_vao != 0U) {
        id = (GLuint)r->crt_vao;
        glDeleteVertexArrays(1, &id);
        r->crt_vao = 0U;
    }
    cb_renderer_destroy_fbo(r);
    free(r->ot_buckets);
    r->ot_buckets  = NULL;
    r->ot_quad_cap = 0U;
    free(r->ot_verts);
    r->ot_verts    = NULL;
    r->ot_vert_cap = 0U;
    cb_mesh_destroy(&r->ot_mesh);
    cb_texture_destroy(&r->atlas);
    cb_shader_destroy(&r->crt_shader);
    cb_shader_destroy(&r->line_shader);
    cb_shader_destroy(&r->world_shader);
}

static cb_vec2 cb_renderer_get_jitter_res(const cb_renderer *r)
{
    if (!r || r->retro_mode == CB_RETRO_OFF) {
        return cb_vec2_make(0.0f, 0.0f);
    }
    if (r->retro_mode == CB_RETRO_EXTREME) {
        return cb_vec2_make(160.0f, 100.0f);
    }
    if (r->retro_mode == CB_RETRO_CRUNCH) {
        return cb_vec2_make(240.0f, 150.0f);
    }
    return cb_vec2_make(320.0f, 200.0f);
}

static f32 cb_renderer_get_warp_strength(const cb_renderer *r)
{
    if (!r || r->retro_mode == CB_RETRO_OFF) {
        return 0.0f;
    }
    if (r->retro_mode == CB_RETRO_EXTREME) {
        return 2.5f;
    }
    if (r->retro_mode == CB_RETRO_CRUNCH) {
        return 1.6f;
    }
    return 1.0f;
}

static cb_vec3 cb_renderer_get_dither_params(const cb_renderer *r)
{
    /* (color_levels, pixel_block_scale_in_fbo, bayer_spread)
     * Since retro modes render directly into a 192p/240p/270p FBO, px_scale=1.0
     * locks the 4x4 Bayer matrix 1:1 to true low-res hardware pixels. */
    if (!r || r->retro_mode == CB_RETRO_OFF) {
        return cb_vec3_make(0.0f, 1.0f, 0.0f);
    }
    if (r->retro_mode == CB_RETRO_EXTREME) {
        return cb_vec3_make(6.0f, 1.0f, 1.35f);
    }
    if (r->retro_mode == CB_RETRO_CRUNCH) {
        return cb_vec3_make(12.0f, 1.0f, 1.15f);
    }
    return cb_vec3_make(20.0f, 1.0f, 0.95f);
}

void cb_renderer_cycle_retro_mode(cb_renderer *r)
{
    if (!r) {
        return;
    }
    /* Cycle strictly across PS1 CRT modes so PS1 hardware limits stay locked */
    if (r->retro_mode == CB_RETRO_JITTER) {
        r->retro_mode = CB_RETRO_CRUNCH;
    } else if (r->retro_mode == CB_RETRO_CRUNCH) {
        r->retro_mode = CB_RETRO_EXTREME;
    } else {
        r->retro_mode = CB_RETRO_JITTER;
    }
    cb_log_info("Retro mode: %s", cb_renderer_retro_mode_name(r));
}

const char *cb_renderer_retro_mode_name(const cb_renderer *r)
{
    if (!r) {
        return "OFF";
    }
    switch (r->retro_mode) {
        case CB_RETRO_JITTER:  return "1998 CRT 360X270 (4:3)";
        case CB_RETRO_CRUNCH:  return "PS1 CRT 320X240 (4:3)";
        case CB_RETRO_EXTREME: return "FEVER 256X192 CRT (4:3)";
        case CB_RETRO_OFF:
        default:               return "OFF";
    }
}

static u32 cb_renderer_get_ot_buckets(const cb_renderer *r)
{
    if (!r) {
        return 0U;
    }
    if (r->retro_mode == CB_RETRO_EXTREME) {
        return 28U; /* Very coarse PS1 Ordering Table -> extreme polygon popping */
    }
    if (r->retro_mode == CB_RETRO_CRUNCH) {
        return 96U; /* Authentic PS1 Ordering Table -> classic corner/edge popping */
    }
    return 0U; /* Hardware Z-buffer enabled */
}

static u32 cb_renderer_get_max_quads(const cb_renderer *r)
{
    if (!r) {
        return 0U;
    }
    if (r->retro_mode == CB_RETRO_EXTREME) {
        return CB_PS1_MAX_QUADS_EXTREME;
    }
    if (r->retro_mode == CB_RETRO_CRUNCH) {
        return CB_PS1_MAX_QUADS_CRUNCH;
    }
    return 0U; /* Unlimited in Z-buffer modes */
}

static void cb_renderer_draw_ot_pass(cb_renderer *r,
                                     const cb_chunk *chunks,
                                     u32 chunk_count,
                                     const cb_frustum *frustum,
                                     cb_vec3 cam_pos,
                                     u32 num_buckets)
{
    u32 counts[CB_OT_MAX_BUCKETS];
    u32 keep_counts[CB_OT_MAX_BUCKETS];
    u32 offsets[CB_OT_MAX_BUCKETS];
    u32 total_quads;
    u32 max_quads;
    u32 draw_quads;
    u32 i;
    u32 pass;
    u32 q;
    u32 b;
    u32 running;
    f32 bucket_scale;

    if (num_buckets == 0U || num_buckets > CB_OT_MAX_BUCKETS) {
        return;
    }

    max_quads = cb_renderer_get_max_quads(r);

    /* Count all visible opaque + translucent quads across frustum-culled chunks */
    total_quads = 0U;
    for (i = 0U; i < chunk_count; ++i) {
        if (cb_chunk_in_fog_range(r, &chunks[i], cam_pos) &&
            cb_chunk_in_frustum(frustum, &chunks[i])) {
            if (chunks[i].opaque_mesh.cpu_quad_count > 0U && chunks[i].opaque_mesh.cpu_quads) {
                total_quads += chunks[i].opaque_mesh.cpu_quad_count;
            }
            if (chunks[i].trans_mesh.cpu_quad_count > 0U && chunks[i].trans_mesh.cpu_quads) {
                total_quads += chunks[i].trans_mesh.cpu_quad_count;
            }
        }
    }

    if (total_quads == 0U) {
        r->last_frame_tris     = 0U;
        r->last_frame_max_tris = max_quads * 2U;
        return;
    }

    /* Grow reusable bucket scratch buffer only when needed */
    if (total_quads > r->ot_quad_cap) {
        u16 *next_b;

        next_b = (u16 *)realloc(r->ot_buckets, (size_t)total_quads * sizeof(u16));
        if (!next_b) {
            return;
        }
        r->ot_buckets  = next_b;
        r->ot_quad_cap = total_quads;
    }

    memset(counts, 0, (size_t)num_buckets * sizeof(u32));
    bucket_scale = (f32)num_buckets / 36.0f;

    /* Pass 1: PS1 GTE-style coarse depth bucketing per quad (distance to its block center) */
    q = 0U;
    for (pass = 0U; pass < 2U; ++pass) {
        for (i = 0U; i < chunk_count; ++i) {
            const cb_mesh *m;

            if (!cb_chunk_in_fog_range(r, &chunks[i], cam_pos) ||
                !cb_chunk_in_frustum(frustum, &chunks[i])) {
                continue;
            }
            m = (pass == 0U) ? &chunks[i].opaque_mesh : &chunks[i].trans_mesh;
            if (m->cpu_quad_count > 0U && m->cpu_quads) {
                f32 base_x;
                f32 base_z;
                u32 qi;

                base_x = (f32)(chunks[i].cx * CB_CHUNK_X) + 0.5f;
                base_z = (f32)(chunks[i].cz * CB_CHUNK_Z) + 0.5f;

                for (qi = 0U; qi < m->cpu_quad_count; ++qi) {
                    const cb_ps1_quad *pq;
                    f32 dx;
                    f32 dy;
                    f32 dz;
                    f32 dist;
                    s32 bi;

                    pq   = &m->cpu_quads[qi];
                    dx   = (base_x + (f32)pq->x) - cam_pos.x;
                    dy   = ((f32)pq->y + 0.5f)   - cam_pos.y;
                    dz   = (base_z + (f32)pq->z) - cam_pos.z;
                    dist = (f32)sqrt((double)(dx * dx + dy * dy + dz * dz));

                    bi = (s32)(dist * bucket_scale);
                    if (bi < 0) {
                        bi = 0;
                    } else if ((u32)bi >= num_buckets) {
                        bi = (s32)(num_buckets - 1U);
                    }

                    r->ot_buckets[q++] = (u16)bi;
                    counts[(u32)bi]   += 1U;
                }
            }
        }
    }

    /* Enforce hard PS1 GTE/GPU polygon budget: keep nearest buckets first */
    draw_quads = 0U;
    for (b = 0U; b < num_buckets; ++b) {
        u32 avail;

        avail = counts[b];
        if (max_quads > 0U && draw_quads + avail > max_quads) {
            avail = max_quads - draw_quads;
        }
        keep_counts[b] = avail;
        draw_quads    += avail;
    }

    if (draw_quads == 0U) {
        r->last_frame_tris     = 0U;
        r->last_frame_max_tris = max_quads * 2U;
        return;
    }

    if (draw_quads * 6U > r->ot_vert_cap) {
        cb_vertex *next_v;

        next_v = (cb_vertex *)realloc(r->ot_verts,
                                      (size_t)(draw_quads * 6U) * sizeof(cb_vertex));
        if (!next_v) {
            return;
        }
        r->ot_verts    = next_v;
        r->ot_vert_cap = draw_quads * 6U;
    }

    /* Prefix sum back-to-front (farthest kept bucket drawn first -> painter's algorithm) */
    running = 0U;
    b       = num_buckets;
    while (b > 0U) {
        --b;
        offsets[b] = running;
        running   += keep_counts[b];
    }

    /* Pass 2: Scatter kept quads into unified back-to-front Ordering Table buffer */
    q = 0U;
    for (pass = 0U; pass < 2U; ++pass) {
        for (i = 0U; i < chunk_count; ++i) {
            const cb_mesh *m;

            if (!cb_chunk_in_fog_range(r, &chunks[i], cam_pos) ||
                !cb_chunk_in_frustum(frustum, &chunks[i])) {
                continue;
            }
            m = (pass == 0U) ? &chunks[i].opaque_mesh : &chunks[i].trans_mesh;
            if (m->cpu_quad_count > 0U && m->cpu_quads) {
                f32 base_x;
                f32 base_z;
                u32 qi;

                base_x = (f32)(chunks[i].cx * CB_CHUNK_X);
                base_z = (f32)(chunks[i].cz * CB_CHUNK_Z);

                for (qi = 0U; qi < m->cpu_quad_count; ++qi) {
                    u32 bk;

                    bk = (u32)r->ot_buckets[q++];
                    if (keep_counts[bk] > 0U) {
                        u32 dst_quad;

                        keep_counts[bk] -= 1U;
                        dst_quad         = offsets[bk]++;
                        cb_ps1_quad_unpack(&m->cpu_quads[qi], base_x, base_z,
                                           &r->ot_verts[dst_quad * 6U]);
                    }
                }
            }
        }
    }

    r->last_frame_tris     = draw_quads * 2U;
    r->last_frame_max_tris = max_quads * 2U;

    cb_mesh_upload_stream(&r->ot_mesh, r->ot_verts, draw_quads * 6U);
    cb_mesh_draw(&r->ot_mesh);
}

static void cb_renderer_update_ps1_stats(cb_renderer *r,
                                         const cb_chunk *chunks,
                                         u32 chunk_count)
{
    u32 ram;
    u32 vram;
    u32 i;

    /* Main RAM: chunk voxel data + compact 6-byte PS1 packed quads + Ordering Table */
    ram = chunk_count * (u32)sizeof(cb_chunk);
    for (i = 0U; i < chunk_count; ++i) {
        ram += chunks[i].opaque_mesh.cpu_quad_cap * (u32)sizeof(cb_ps1_quad);
        ram += chunks[i].trans_mesh.cpu_quad_cap  * (u32)sizeof(cb_ps1_quad);
    }
    ram += r->ot_vert_cap * (u32)sizeof(cb_vertex);
    ram += r->ot_quad_cap * (u32)sizeof(u16);

    /* PS1 1 MB VRAM: 16-bit double-buffered framebuffer + 16-bit atlas/font + active OT */
    vram = (u32)(r->fbo_w * r->fbo_h * 2 * 2);
    vram += (u32)(r->atlas.width * r->atlas.height * 2);
    vram += (128U * 48U * 2U); /* 8x8 bitmap font in 16-bit CLUT/RGB555 */
    vram += (r->last_frame_tris * 3U * (u32)sizeof(cb_vertex));

    r->last_ram_bytes  = ram;
    r->last_vram_bytes = vram;
}

void cb_renderer_begin_frame(cb_renderer *r, s32 win_w, s32 win_h)
{
    s32 low_w;
    s32 low_h;

    if (!r) {
        return;
    }

    cb_renderer_get_low_res(r, &low_w, &low_h);
    if (low_w > 0 && low_h > 0 && cb_renderer_ensure_fbo(r, low_w, low_h)) {
        glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)r->fbo);
        glViewport(0, 0, (GLsizei)low_w, (GLsizei)low_h);
    } else {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        if (win_w > 0 && win_h > 0) {
            glViewport(0, 0, (GLsizei)win_w, (GLsizei)win_h);
        }
    }

    glClearColor(r->sky_color.x, r->sky_color.y, r->sky_color.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void cb_renderer_present(const cb_renderer *r, s32 win_w, s32 win_h)
{
    f32 curvature;
    f32 scanlines;
    f32 bloom;
    f32 mask;

    if (!r || r->retro_mode == CB_RETRO_OFF || r->fbo == 0U || r->crt_vao == 0U) {
        return;
    }

    if (r->retro_mode == CB_RETRO_EXTREME) {
        curvature = 0.22f;
        scanlines = 0.85f;
        bloom     = 0.42f;
        mask      = 0.16f;
    } else if (r->retro_mode == CB_RETRO_CRUNCH) {
        curvature = 0.16f;
        scanlines = 0.68f;
        bloom     = 0.30f;
        mask      = 0.12f;
    } else {
        curvature = 0.10f;
        scanlines = 0.45f;
        bloom     = 0.20f;
        mask      = 0.08f;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (win_w > 0 && win_h > 0) {
        s32 vp_x;
        s32 vp_y;
        s32 vp_w;
        s32 vp_h;

        /* Clear full window to black for crisp 4:3 pillarboxing/letterboxing */
        glViewport(0, 0, (GLsizei)win_w, (GLsizei)win_h);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        cb_renderer_calc_4x3_viewport(win_w, win_h, &vp_x, &vp_y, &vp_w, &vp_h);
        glViewport((GLint)vp_x, (GLint)vp_y, (GLsizei)vp_w, (GLsizei)vp_h);
    }

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    cb_shader_use(&r->crt_shader);
    cb_shader_set_s32(&r->crt_shader, "u_scene", 0);
    cb_shader_set_vec2(&r->crt_shader, "u_low_res",
                       cb_vec2_make((f32)r->fbo_w, (f32)r->fbo_h));
    cb_shader_set_f32(&r->crt_shader, "u_curvature", curvature);
    cb_shader_set_f32(&r->crt_shader, "u_scanline_strength", scanlines);
    cb_shader_set_f32(&r->crt_shader, "u_bloom_strength", bloom);
    cb_shader_set_f32(&r->crt_shader, "u_mask_strength", mask);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, (GLuint)r->fbo_color_tex);

    glBindVertexArray((GLuint)r->crt_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
}

static cb_bool cb_chunk_in_frustum(const cb_frustum *frustum, const cb_chunk *c)
{
    cb_vec3 min_p;
    cb_vec3 max_p;

    min_p = cb_vec3_make((f32)(c->cx * CB_CHUNK_X), 0.0f, (f32)(c->cz * CB_CHUNK_Z));
    max_p = cb_vec3_make(min_p.x + (f32)CB_CHUNK_X, (f32)CB_CHUNK_Y, min_p.z + (f32)CB_CHUNK_Z);
    return cb_frustum_intersects_aabb(frustum, min_p, max_p);
}

void cb_renderer_draw_chunks(cb_renderer *r,
                             const cb_chunk *chunks,
                             u32 chunk_count,
                             const cb_mat4 *view_proj,
                             cb_vec3 cam_pos)
{
    cb_frustum frustum;
    u32 ot_buckets;
    u32 i;

    if (!r || !chunks || chunk_count == 0U || !view_proj) {
        return;
    }

    cb_frustum_extract(&frustum, view_proj);
    ot_buckets = cb_renderer_get_ot_buckets(r);

    cb_shader_use(&r->world_shader);
    cb_shader_set_mat4(&r->world_shader, "u_view_proj", view_proj);
    cb_shader_set_vec3(&r->world_shader, "u_cam_pos", cam_pos);
    cb_shader_set_vec2(&r->world_shader, "u_jitter_res", cb_renderer_get_jitter_res(r));
    cb_shader_set_f32(&r->world_shader, "u_warp_strength", cb_renderer_get_warp_strength(r));
    cb_shader_set_vec3(&r->world_shader, "u_dither_params", cb_renderer_get_dither_params(r));
    cb_shader_set_vec3(&r->world_shader, "u_fog_color", r->sky_color);
    cb_shader_set_f32(&r->world_shader, "u_fog_start", r->fog_start);
    cb_shader_set_f32(&r->world_shader, "u_fog_end", r->fog_end);
    cb_shader_set_s32(&r->world_shader, "u_atlas", 0);
    cb_texture_bind(&r->atlas, 0U);

    if (ot_buckets > 0U) {
        /* Authentic PS1 no-Z-buffer painter's algorithm via unified Ordering Table */
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_CULL_FACE);

        cb_renderer_draw_ot_pass(r, chunks, chunk_count, &frustum,
                                 cam_pos, ot_buckets);
        cb_renderer_update_ps1_stats(r, chunks, chunk_count);

        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glEnable(GL_CULL_FACE);
        glDisable(GL_BLEND);
        return;
    }

    /* Standard hardware Z-buffer path */
    glEnable(GL_DEPTH_TEST);
    r->last_frame_tris     = 0U;
    r->last_frame_max_tris = 0U;

    /* Pass 1: Opaque geometry with depth write enabled */
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);

    for (i = 0U; i < chunk_count; ++i) {
        if (chunks[i].opaque_mesh.vertex_count > 0U &&
            cb_chunk_in_fog_range(r, &chunks[i], cam_pos) &&
            cb_chunk_in_frustum(&frustum, &chunks[i])) {
            cb_mesh_draw(&chunks[i].opaque_mesh);
            r->last_frame_tris += (chunks[i].opaque_mesh.vertex_count / 3U);
        }
    }

    /* Pass 2: Translucent geometry (water, glass) with alpha blending */
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);

    for (i = 0U; i < chunk_count; ++i) {
        if (chunks[i].trans_mesh.vertex_count > 0U &&
            cb_chunk_in_fog_range(r, &chunks[i], cam_pos) &&
            cb_chunk_in_frustum(&frustum, &chunks[i])) {
            cb_mesh_draw(&chunks[i].trans_mesh);
            r->last_frame_tris += (chunks[i].trans_mesh.vertex_count / 3U);
        }
    }

    cb_renderer_update_ps1_stats(r, chunks, chunk_count);

    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);
}

void cb_renderer_draw_chunks_cam(cb_renderer *r,
                                 const cb_chunk *chunks,
                                 u32 chunk_count,
                                 const cb_camera *cam,
                                 f32 aspect)
{
    cb_mat4 vp;

    if (!cam) {
        return;
    }
    vp = cb_camera_view_proj(cam, aspect);
    cb_renderer_draw_chunks(r, chunks, chunk_count, &vp, cam->pos);
}

void cb_renderer_draw_block_outline(const cb_renderer *r,
                                    const cb_mat4 *view_proj,
                                    s32 bx, s32 by, s32 bz)
{
    cb_mat4 model;
    cb_mat4 mvp;

    if (!r || !view_proj || r->outline_vao == 0U) {
        return;
    }

    model = cb_mat4_translate(cb_vec3_make((f32)bx, (f32)by, (f32)bz));
    mvp   = cb_mat4_mul(*view_proj, model);

    cb_shader_use(&r->line_shader);
    cb_shader_set_mat4(&r->line_shader, "u_mvp", &mvp);
    cb_shader_set_vec2(&r->line_shader, "u_jitter_res", cb_renderer_get_jitter_res(r));
    cb_shader_set_vec3(&r->line_shader, "u_color", cb_vec3_make(0.08f, 0.08f, 0.08f));

    glBindVertexArray((GLuint)r->outline_vao);
    glDrawArrays(GL_LINES, 0, 24);
    glBindVertexArray(0);
}
