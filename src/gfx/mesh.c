#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "cb_gl.h"
#include "gfx/mesh.h"
#include "gfx/texture.h"

#define CB_GL_OFFSET(type, field) ((const void *)offsetof(type, field))

static const f32 g_ps1_face_verts[6][4][3] = {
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

void cb_ps1_quad_unpack(const cb_ps1_quad *q, f32 base_x, f32 base_z, cb_vertex out[6])
{
    static const int tri_idx[6] = { 0, 1, 2, 0, 2, 3 };
    int face;
    f32 top_h;
    f32 light;
    f32 wx;
    f32 wy;
    f32 wz;
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
    f32 uvs[4][2];
    int i;

    face  = (int)(q->face & 7U);
    top_h = ((q->face & 0x80U) != 0U) ? 0.875f : 1.0f;
    light = (f32)q->light / 255.0f;
    wx    = base_x + (f32)q->x;
    wy    = (f32)q->y;
    wz    = base_z + (f32)q->z;

    cb_atlas_get_uv(q->tile, &u0, &v0, &u1, &v1);
    uvs[0][0] = u0; uvs[0][1] = v1;
    uvs[1][0] = u1; uvs[1][1] = v1;
    uvs[2][0] = u1; uvs[2][1] = v0;
    uvs[3][0] = u0; uvs[3][1] = v0;

    for (i = 0; i < 6; ++i) {
        int c;
        f32 vy;

        c  = tri_idx[i];
        vy = g_ps1_face_verts[face][c][1];
        if (vy > 0.5f) {
            vy = top_h;
        }
        out[i].x     = wx + g_ps1_face_verts[face][c][0];
        out[i].y     = wy + vy;
        out[i].z     = wz + g_ps1_face_verts[face][c][2];
        out[i].u     = uvs[c][0];
        out[i].v     = uvs[c][1];
        out[i].light = light;
    }
}

void cb_mesh_init(cb_mesh *mesh)
{
    GLuint vao;
    GLuint vbo;

    if (!mesh) {
        return;
    }

    vao = 0U;
    vbo = 0U;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    /* location 0: position (vec3) */
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          (GLsizei)sizeof(cb_vertex),
                          CB_GL_OFFSET(cb_vertex, x));

    /* location 1: uv (vec2) */
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
                          (GLsizei)sizeof(cb_vertex),
                          CB_GL_OFFSET(cb_vertex, u));

    /* location 2: light (float) */
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE,
                          (GLsizei)sizeof(cb_vertex),
                          CB_GL_OFFSET(cb_vertex, light));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    mesh->vao            = (u32)vao;
    mesh->vbo            = (u32)vbo;
    mesh->vertex_count   = 0U;
    mesh->cpu_quads      = NULL;
    mesh->cpu_quad_count = 0U;
    mesh->cpu_quad_cap   = 0U;
}

void cb_mesh_upload(cb_mesh *mesh, const cb_vertex *verts, u32 count)
{
    if (!mesh) {
        return;
    }
    if (mesh->vao == 0U || mesh->vbo == 0U) {
        cb_mesh_init(mesh);
    }

    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)mesh->vbo);
    if (verts && count > 0U) {
        glBufferData(GL_ARRAY_BUFFER,
                     (GLsizeiptr)((size_t)count * sizeof(cb_vertex)),
                     verts,
                     GL_STATIC_DRAW);
        mesh->vertex_count = count;
    } else {
        glBufferData(GL_ARRAY_BUFFER, 0, NULL, GL_STATIC_DRAW);
        mesh->vertex_count = 0U;
    }
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void cb_mesh_upload_quads(cb_mesh *mesh, const cb_ps1_quad *quads, u32 quad_count,
                          const cb_vertex *verts, u32 vert_count)
{
    cb_mesh_upload(mesh, verts, vert_count);
    if (!mesh) {
        return;
    }
    if (quads && quad_count > 0U) {
        if (quad_count > mesh->cpu_quad_cap) {
            cb_ps1_quad *next;

            next = (cb_ps1_quad *)realloc(mesh->cpu_quads,
                                          (size_t)quad_count * sizeof(cb_ps1_quad));
            if (next) {
                mesh->cpu_quads    = next;
                mesh->cpu_quad_cap = quad_count;
            }
        }
        if (mesh->cpu_quads && mesh->cpu_quad_cap >= quad_count) {
            memcpy(mesh->cpu_quads, quads, (size_t)quad_count * sizeof(cb_ps1_quad));
            mesh->cpu_quad_count = quad_count;
        }
    } else {
        mesh->cpu_quad_count = 0U;
    }
}

void cb_mesh_upload_stream(cb_mesh *mesh, const cb_vertex *verts, u32 count)
{
    if (!mesh) {
        return;
    }
    if (mesh->vao == 0U || mesh->vbo == 0U) {
        cb_mesh_init(mesh);
    }

    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)mesh->vbo);
    if (verts && count > 0U) {
        glBufferData(GL_ARRAY_BUFFER,
                     (GLsizeiptr)((size_t)count * sizeof(cb_vertex)),
                     verts,
                     GL_STREAM_DRAW);
        mesh->vertex_count = count;
    } else {
        mesh->vertex_count = 0U;
    }
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void cb_mesh_draw(const cb_mesh *mesh)
{
    if (!mesh || mesh->vao == 0U || mesh->vertex_count == 0U) {
        return;
    }

    glBindVertexArray((GLuint)mesh->vao);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)mesh->vertex_count);
    glBindVertexArray(0);
}

void cb_mesh_destroy(cb_mesh *mesh)
{
    GLuint id;

    if (!mesh) {
        return;
    }
    if (mesh->vbo != 0U) {
        id = (GLuint)mesh->vbo;
        glDeleteBuffers(1, &id);
        mesh->vbo = 0U;
    }
    if (mesh->vao != 0U) {
        id = (GLuint)mesh->vao;
        glDeleteVertexArrays(1, &id);
        mesh->vao = 0U;
    }
    if (mesh->cpu_quads) {
        free(mesh->cpu_quads);
        mesh->cpu_quads = NULL;
    }
    mesh->cpu_quad_count = 0U;
    mesh->cpu_quad_cap   = 0U;
    mesh->vertex_count   = 0U;
}
