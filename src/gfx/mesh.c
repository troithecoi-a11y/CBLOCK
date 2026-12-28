#include <stddef.h>

#include "cb_gl.h"
#include "gfx/mesh.h"

#define CB_GL_OFFSET(type, field) ((const void *)offsetof(type, field))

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
    mesh->vertex_count = 0U;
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
    mesh->vertex_count   = 0U;
}
