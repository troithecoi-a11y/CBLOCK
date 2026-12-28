#ifndef CBLOCK_GFX_MESH_H
#define CBLOCK_GFX_MESH_H

#include "core/types.h"

/* Compact voxel vertex (24 bytes):
 *   location 0: vec3 position (x, y, z)
 *   location 1: vec2 uv       (u, v)
 *   location 2: float light   (face shade * sky light)
 */
typedef struct cb_vertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    f32 light;
} cb_vertex;

/* Ultra-compact 6-byte PS1 packed quad (24x smaller than 6 float vertices):
 *   x, y, z : local chunk coordinates (0..15, 0..63, 0..15)
 *   face    : bits 0..2 = face dir (0..5), bit 7 = lowered water surface (0.875)
 *   tile    : atlas tile index (0..63)
 *   light   : quantized face shade * sky light (0..255)
 */
typedef struct cb_ps1_quad {
    u8 x;
    u8 y;
    u8 z;
    u8 face;
    u8 tile;
    u8 light;
} cb_ps1_quad;

typedef struct cb_mesh {
    u32          vao;
    u32          vbo;
    u32          vertex_count;
    cb_ps1_quad *cpu_quads;
    u32          cpu_quad_count;
    u32          cpu_quad_cap;
} cb_mesh;

void cb_ps1_quad_unpack(const cb_ps1_quad *q, f32 base_x, f32 base_z, cb_vertex out[6]);

void cb_mesh_init(cb_mesh *mesh);
void cb_mesh_upload(cb_mesh *mesh, const cb_vertex *verts, u32 count);
void cb_mesh_upload_quads(cb_mesh *mesh, const cb_ps1_quad *quads, u32 quad_count,
                          const cb_vertex *verts, u32 vert_count);
void cb_mesh_upload_stream(cb_mesh *mesh, const cb_vertex *verts, u32 count);
void cb_mesh_draw(const cb_mesh *mesh);
void cb_mesh_destroy(cb_mesh *mesh);

#endif /* CBLOCK_GFX_MESH_H */
