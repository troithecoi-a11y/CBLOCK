#ifndef CBLOCK_GFX_RENDERER_H
#define CBLOCK_GFX_RENDERER_H

#include "core/math.h"
#include "core/types.h"
#include "gfx/camera.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "gfx/view.h"
#include "world/chunk.h"

typedef struct cb_renderer {
    cb_shader     world_shader;
    cb_shader     line_shader;
    cb_texture    atlas;
    u32           outline_vao;
    u32           outline_vbo;
    u32           fbo;
    u32           fbo_color_tex;
    u32           fbo_depth_rbo;
    s32           fbo_w;
    s32           fbo_h;
    cb_vec3       sky_color;
    f32           fog_start;
    f32           fog_end;
    cb_retro_mode   retro_mode;
    cb_retro_params params; /* for the frame being drawn */
    u32             last_frame_tris;
} cb_renderer;

cb_bool     cb_renderer_init(cb_renderer *r);
void        cb_renderer_destroy(cb_renderer *r);
void        cb_renderer_cycle_retro_mode(cb_renderer *r);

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
