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

typedef struct cb_mesh {
    u32          vao;
    u32          vbo;
    u32          vertex_count;
} cb_mesh;

void cb_mesh_init(cb_mesh *mesh);
void cb_mesh_upload(cb_mesh *mesh, const cb_vertex *verts, u32 count);
void cb_mesh_draw(const cb_mesh *mesh);
void cb_mesh_destroy(cb_mesh *mesh);

#endif /* CBLOCK_GFX_MESH_H */
