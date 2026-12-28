#ifndef CBLOCK_GFX_RENDERER_H
#define CBLOCK_GFX_RENDERER_H

#include "core/math.h"
#include "core/types.h"
#include "gfx/camera.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "world/chunk.h"

typedef enum cb_retro_mode {
    CB_RETRO_OFF     = 0,
    CB_RETRO_JITTER  = 1,
    CB_RETRO_CRUNCH  = 2,
    CB_RETRO_EXTREME = 3,
    CB_RETRO_COUNT   = 4
} cb_retro_mode;

typedef struct cb_renderer {
    cb_shader     world_shader;
    cb_shader     line_shader;
    cb_shader     crt_shader;
    cb_texture    atlas;
    u32           outline_vao;
    u32           outline_vbo;
    u32           crt_vao;
    u32           fbo;
    u32           fbo_color_tex;
    u32           fbo_depth_rbo;
    s32           fbo_w;
    s32           fbo_h;
    cb_mesh       ot_mesh;
    cb_vertex    *ot_verts;
    u32           ot_vert_cap;
    u16          *ot_buckets;
    u32           ot_quad_cap;
    cb_vec3       sky_color;
    f32           fog_start;
    f32           fog_end;
    cb_retro_mode retro_mode;
    u32           last_frame_tris;
    u32           last_frame_max_tris;
    u32           last_ram_bytes;
    u32           last_vram_bytes;
} cb_renderer;

cb_bool     cb_renderer_init(cb_renderer *r);
void        cb_renderer_destroy(cb_renderer *r);
void        cb_renderer_cycle_retro_mode(cb_renderer *r);
const char *cb_renderer_retro_mode_name(const cb_renderer *r);

void    cb_renderer_calc_4x3_viewport(s32 win_w, s32 win_h,
                                      s32 *out_x, s32 *out_y,
                                      s32 *out_w, s32 *out_h);
void    cb_renderer_begin_frame(cb_renderer *r, s32 win_w, s32 win_h);
void    cb_renderer_present(const cb_renderer *r, s32 win_w, s32 win_h);
void    cb_renderer_draw_chunks(cb_renderer *r,
                                const cb_chunk *chunks,
                                u32 chunk_count,
                                const cb_mat4 *view_proj,
                                cb_vec3 cam_pos);
void    cb_renderer_draw_chunks_cam(cb_renderer *r,
                                    const cb_chunk *chunks,
                                    u32 chunk_count,
                                    const cb_camera *cam,
                                    f32 aspect);
void    cb_renderer_draw_block_outline(const cb_renderer *r,
                                       const cb_mat4 *view_proj,
                                       s32 bx, s32 by, s32 bz);

#endif /* CBLOCK_GFX_RENDERER_H */
