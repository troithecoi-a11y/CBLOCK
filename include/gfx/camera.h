#ifndef CBLOCK_GFX_CAMERA_H
#define CBLOCK_GFX_CAMERA_H

#include "core/math.h"
#include "core/types.h"

typedef struct cb_camera {
    cb_vec3 pos;
    f32     yaw;     /* radians: 0 looks along -Z, +yaw turns right */
    f32     pitch;   /* radians: clamped to [-89 deg, +89 deg] */
    f32     fov_deg;
    f32     near_z;
    f32     far_z;
    cb_vec3 forward;
    cb_vec3 right;
    cb_vec3 up;
} cb_camera;

void    cb_camera_init(cb_camera *cam, cb_vec3 pos, f32 yaw_rad, f32 pitch_rad);
void    cb_camera_rotate(cb_camera *cam, f32 dyaw, f32 dpitch);
void    cb_camera_update_vectors(cb_camera *cam);

cb_mat4 cb_camera_view_matrix(const cb_camera *cam);
cb_mat4 cb_camera_proj_matrix(const cb_camera *cam, f32 aspect);
cb_mat4 cb_camera_view_proj(const cb_camera *cam, f32 aspect);

typedef struct cb_frustum {
    cb_vec4 planes[6]; /* Left, Right, Bottom, Top, Near, Far (inward normals) */
} cb_frustum;

void    cb_frustum_extract(cb_frustum *f, const cb_mat4 *vp);
cb_bool cb_frustum_intersects_aabb(const cb_frustum *f, cb_vec3 min_p, cb_vec3 max_p);

#endif /* CBLOCK_GFX_CAMERA_H */
