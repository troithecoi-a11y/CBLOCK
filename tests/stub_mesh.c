/* Stands in for src/gfx/mesh.c, so meshing is tested without a graphics
 * card and a mesh that is never destroyed can be counted. */
#include <stddef.h>

#include "gfx/mesh.h"
#include "stub_mesh.h"

static int g_live = 0;

void cb_mesh_init(cb_mesh *mesh)
{
    g_live += 1;
    mesh->vao          = 1U;
    mesh->vbo          = 1U;
    mesh->vertex_count = 0U;
}

void cb_mesh_upload(cb_mesh *mesh, const cb_vertex *verts, u32 count)
{
    if (mesh->vao == 0U) {
        cb_mesh_init(mesh);
    }
    mesh->vertex_count = verts ? count : 0U;
}

void cb_mesh_draw(const cb_mesh *mesh)
{
    (void)mesh;
}

void cb_mesh_destroy(cb_mesh *mesh)
{
    if (mesh && mesh->vao != 0U) {
        g_live -= 1;
        mesh->vao          = 0U;
        mesh->vbo          = 0U;
        mesh->vertex_count = 0U;
    }
}

int cb_stub_live_meshes(void)
{
    return g_live;
}
