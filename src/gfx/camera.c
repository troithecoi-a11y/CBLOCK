#include <math.h>

#include "gfx/camera.h"

#define CB_CAMERA_MAX_PITCH (CB_DEG2RAD(89.0f))

void cb_camera_init(cb_camera *cam, cb_vec3 pos, f32 yaw_rad, f32 pitch_rad)
{
    if (!cam) {
        return;
    }
    cam->pos     = pos;
    cam->yaw     = yaw_rad;
    cam->pitch   = pitch_rad;
    cam->fov_deg = 70.0f;
    cam->near_z  = 0.08f;
    cam->far_z   = 300.0f;
    cb_camera_update_vectors(cam);
}

void cb_camera_rotate(cb_camera *cam, f32 dyaw, f32 dpitch)
{
    if (!cam) {
        return;
    }
    cam->yaw   += dyaw;
    cam->pitch += dpitch;
    cb_camera_update_vectors(cam);
}

void cb_camera_update_vectors(cb_camera *cam)
{
    f32 cp;
    f32 sp;
    f32 cy;
    f32 sy;
    cb_vec3 world_up;

    if (!cam) {
        return;
    }

    if (cam->pitch > CB_CAMERA_MAX_PITCH) {
        cam->pitch = CB_CAMERA_MAX_PITCH;
    } else if (cam->pitch < -CB_CAMERA_MAX_PITCH) {
        cam->pitch = -CB_CAMERA_MAX_PITCH;
    }

    cp = (f32)cos((double)cam->pitch);
    sp = (f32)sin((double)cam->pitch);
    cy = (f32)cos((double)cam->yaw);
    sy = (f32)sin((double)cam->yaw);

    world_up     = cb_vec3_make(0.0f, 1.0f, 0.0f);
    cam->forward = cb_vec3_normalize(cb_vec3_make(sy * cp, sp, -cy * cp));
    cam->right   = cb_vec3_normalize(cb_vec3_cross(cam->forward, world_up));
    cam->up      = cb_vec3_cross(cam->right, cam->forward);
}

cb_mat4 cb_camera_view_matrix(const cb_camera *cam)
{
    cb_vec3 target;

    if (!cam) {
        return cb_mat4_identity();
    }
    target = cb_vec3_add(cam->pos, cam->forward);
    return cb_mat4_look_at(cam->pos, target, cam->up);
}

cb_mat4 cb_camera_proj_matrix(const cb_camera *cam, f32 aspect)
{
    f32 safe_aspect;

    if (!cam) {
        return cb_mat4_identity();
    }
    safe_aspect = (aspect > 0.001f) ? aspect : (16.0f / 9.0f);
    return cb_mat4_perspective(CB_DEG2RAD(cam->fov_deg),
                               safe_aspect,
                               cam->near_z,
                               cam->far_z);
}

cb_mat4 cb_camera_view_proj(const cb_camera *cam, f32 aspect)
{
    cb_mat4 view;
    cb_mat4 proj;

    view = cb_camera_view_matrix(cam);
    proj = cb_camera_proj_matrix(cam, aspect);
    return cb_mat4_mul(proj, view);
}

static cb_vec4 cb_normalize_plane(f32 a, f32 b, f32 c, f32 d)
{
    f32 len;

    len = (f32)sqrt((double)(a * a + b * b + c * c));
    if (len > 1e-6f) {
        f32 inv;

        inv = 1.0f / len;
        return cb_vec4_make(a * inv, b * inv, c * inv, d * inv);
    }
    return cb_vec4_make(0.0f, 0.0f, 0.0f, 0.0f);
}

void cb_frustum_extract(cb_frustum *f, const cb_mat4 *vp)
{
    const f32 *m;

    if (!f || !vp) {
        return;
    }
    m = vp->m;

    /* Gribb-Hartmann plane extraction (column-major: row r = m[0+r], m[4+r], m[8+r], m[12+r]) */
    /* Left:   row3 + row0 */
    f->planes[0] = cb_normalize_plane(m[3] + m[0], m[7] + m[4], m[11] + m[8],  m[15] + m[12]);
    /* Right:  row3 - row0 */
    f->planes[1] = cb_normalize_plane(m[3] - m[0], m[7] - m[4], m[11] - m[8],  m[15] - m[12]);
    /* Bottom: row3 + row1 */
    f->planes[2] = cb_normalize_plane(m[3] + m[1], m[7] + m[5], m[11] + m[9],  m[15] + m[13]);
    /* Top:    row3 - row1 */
    f->planes[3] = cb_normalize_plane(m[3] - m[1], m[7] - m[5], m[11] - m[9],  m[15] - m[13]);
    /* Near:   row3 + row2 */
    f->planes[4] = cb_normalize_plane(m[3] + m[2], m[7] + m[6], m[11] + m[10], m[15] + m[14]);
    /* Far:    row3 - row2 */
    f->planes[5] = cb_normalize_plane(m[3] - m[2], m[7] - m[6], m[11] - m[10], m[15] - m[14]);
}

cb_bool cb_frustum_intersects_aabb(const cb_frustum *f, cb_vec3 min_p, cb_vec3 max_p)
{
    int i;

    if (!f) {
        return CB_TRUE;
    }

    for (i = 0; i < 6; ++i) {
        cb_vec4 p;
        f32 px;
        f32 py;
        f32 pz;

        p  = f->planes[i];
        px = (p.x >= 0.0f) ? max_p.x : min_p.x;
        py = (p.y >= 0.0f) ? max_p.y : min_p.y;
        pz = (p.z >= 0.0f) ? max_p.z : min_p.z;

        if (p.x * px + p.y * py + p.z * pz + p.w < 0.0f) {
            return CB_FALSE;
        }
    }
    return CB_TRUE;
}
