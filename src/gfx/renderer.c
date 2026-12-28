#include <stddef.h>

#include "cb_gl.h"
#include "core/log.h"
#include "gfx/renderer.h"
#include "world/world.h"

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

cb_bool cb_renderer_init(cb_renderer *r)
{
    if (!r) {
        return CB_FALSE;
    }

    r->outline_vao   = 0U;
    r->outline_vbo   = 0U;
    r->fbo           = 0U;
    r->fbo_color_tex = 0U;
    r->fbo_depth_rbo = 0U;
    r->fbo_w         = 0;
    r->fbo_h         = 0;
    r->sky_color           = cb_vec3_make(0.50f, 0.60f, 0.70f);
    r->fog_start       = 48.0f; /* light haze toward the far edge of the map */
    r->fog_end         = 200.0f;
    r->retro_mode      = CB_RETRO_OFF;
    r->last_frame_tris = 0U;
    cb_retro_params_for(CB_RETRO_OFF, 0, 0, &r->params);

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

    if (!cb_texture_load_png(&r->atlas, "assets/textures/atlas.png")) {
        cb_log_error("cb_renderer_init: failed to load texture atlas");
        cb_shader_destroy(&r->line_shader);
        cb_shader_destroy(&r->world_shader);
        return CB_FALSE;
    }

    cb_renderer_init_outline(r);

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
    cb_renderer_destroy_fbo(r);
    cb_texture_destroy(&r->atlas);
    cb_shader_destroy(&r->line_shader);
    cb_shader_destroy(&r->world_shader);
}

void cb_renderer_cycle_retro_mode(cb_renderer *r)
{
    if (!r) {
        return;
    }
    r->retro_mode = cb_retro_next(r->retro_mode);
    cb_log_info("Retro shaders: %s", cb_retro_name(r->retro_mode));
}

void cb_renderer_begin_frame(cb_renderer *r, s32 win_w, s32 win_h)
{
    if (!r) {
        return;
    }

    cb_retro_params_for(r->retro_mode, win_w, win_h, &r->params);
    if (r->params.low_w > 0 &&
        cb_renderer_ensure_fbo(r, r->params.low_w, r->params.low_h)) {
        glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)r->fbo);
        glViewport(0, 0, (GLsizei)r->params.low_w, (GLsizei)r->params.low_h);
    } else {
        r->params.low_w = 0; /* drawing straight to the window */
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
    if (!r || r->params.low_w <= 0 || win_w <= 0 || win_h <= 0) {
        return;
    }

    /* Nearest filtering keeps the low-resolution pixels sharp */
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)r->fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, (GLint)r->fbo_w, (GLint)r->fbo_h,
                      0, 0, (GLint)win_w, (GLint)win_h,
                      GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, (GLsizei)win_w, (GLsizei)win_h);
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
    f32 dist_sq[CB_WORLD_CHUNK_COUNT];
    u32 order[CB_WORLD_CHUNK_COUNT];
    u32 i;

    if (!r || !chunks || chunk_count == 0U || !view_proj) {
        return;
    }
    if (chunk_count > CB_WORLD_CHUNK_COUNT) {
        chunk_count = CB_WORLD_CHUNK_COUNT;
    }

    cb_frustum_extract(&frustum, view_proj);

    cb_shader_use(&r->world_shader);
    cb_shader_set_mat4(&r->world_shader, "u_view_proj", view_proj);
    cb_shader_set_vec3(&r->world_shader, "u_cam_pos", cam_pos);
    cb_shader_set_vec2(&r->world_shader, "u_jitter_res",
                       cb_vec2_make(r->params.jitter_x, r->params.jitter_y));
    cb_shader_set_f32(&r->world_shader, "u_warp_strength", r->params.warp);
    cb_shader_set_vec3(&r->world_shader, "u_dither_params",
                       cb_vec3_make(r->params.levels, 1.0f, r->params.spread));
    cb_shader_set_vec3(&r->world_shader, "u_fog_color", r->sky_color);
    cb_shader_set_f32(&r->world_shader, "u_fog_start", r->fog_start);
    cb_shader_set_f32(&r->world_shader, "u_fog_end", r->fog_end);
    cb_shader_set_s32(&r->world_shader, "u_atlas", 0);
    cb_texture_bind(&r->atlas, 0U);

    glEnable(GL_DEPTH_TEST);
    r->last_frame_tris = 0U;

    /* Pass 1: Opaque geometry with depth write enabled */
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);

    for (i = 0U; i < chunk_count; ++i) {
        f32 dx;
        f32 dz;

        dx = (f32)(chunks[i].cx * CB_CHUNK_X) + (f32)CB_CHUNK_X * 0.5f - cam_pos.x;
        dz = (f32)(chunks[i].cz * CB_CHUNK_Z) + (f32)CB_CHUNK_Z * 0.5f - cam_pos.z;
        dist_sq[i] = dx * dx + dz * dz;

        if (chunks[i].opaque_mesh.vertex_count > 0U &&
            cb_chunk_in_frustum(&frustum, &chunks[i])) {
            cb_mesh_draw(&chunks[i].opaque_mesh);
            r->last_frame_tris += (chunks[i].opaque_mesh.vertex_count / 3U);
        }
    }

    /* Pass 2: water and glass, farthest chunk first so they blend correctly */
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);

    cb_order_far_to_near(dist_sq, chunk_count, order);
    for (i = 0U; i < chunk_count; ++i) {
        const cb_chunk *c;

        c = &chunks[order[i]];
        if (c->trans_mesh.vertex_count > 0U &&
            cb_chunk_in_frustum(&frustum, c)) {
            cb_mesh_draw(&c->trans_mesh);
            r->last_frame_tris += (c->trans_mesh.vertex_count / 3U);
        }
    }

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
    cb_shader_set_vec2(&r->line_shader, "u_jitter_res", cb_vec2_make(r->params.jitter_x, r->params.jitter_y));
    cb_shader_set_vec3(&r->line_shader, "u_color", cb_vec3_make(0.08f, 0.08f, 0.08f));

    glBindVertexArray((GLuint)r->outline_vao);
    glDrawArrays(GL_LINES, 0, 24);
    glBindVertexArray(0);
}
