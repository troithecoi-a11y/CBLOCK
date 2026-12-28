#include <math.h>

#include "world/block.h"
#include "world/raycast.h"

#define CB_RAY_INF 1e30f

cb_raycast_hit cb_world_raycast(const cb_world *world,
                                cb_vec3 origin,
                                cb_vec3 dir,
                                f32 max_dist)
{
    cb_raycast_hit res;
    cb_vec3 d;
    s32 x;
    s32 y;
    s32 z;
    s32 step_x;
    s32 step_y;
    s32 step_z;
    f32 t_max_x;
    f32 t_max_y;
    f32 t_max_z;
    f32 t_delta_x;
    f32 t_delta_y;
    f32 t_delta_z;
    s32 nx;
    s32 ny;
    s32 nz;
    f32 t;

    res.hit  = CB_FALSE;
    res.bx   = 0;
    res.by   = 0;
    res.bz   = 0;
    res.nx   = 0;
    res.ny   = 0;
    res.nz   = 0;
    res.dist = 0.0f;

    if (!world || max_dist <= 0.0f) {
        return res;
    }

    d = cb_vec3_normalize(dir);
    if (cb_vec3_length(d) < 1e-6f) {
        return res;
    }

    x = (s32)floor((double)origin.x);
    y = (s32)floor((double)origin.y);
    z = (s32)floor((double)origin.z);

    if (d.x > 1e-6f) {
        step_x    = 1;
        t_delta_x = 1.0f / d.x;
        t_max_x   = ((f32)(x + 1) - origin.x) * t_delta_x;
    } else if (d.x < -1e-6f) {
        step_x    = -1;
        t_delta_x = -1.0f / d.x;
        t_max_x   = (origin.x - (f32)x) * t_delta_x;
    } else {
        step_x    = 0;
        t_delta_x = CB_RAY_INF;
        t_max_x   = CB_RAY_INF;
    }

    if (d.y > 1e-6f) {
        step_y    = 1;
        t_delta_y = 1.0f / d.y;
        t_max_y   = ((f32)(y + 1) - origin.y) * t_delta_y;
    } else if (d.y < -1e-6f) {
        step_y    = -1;
        t_delta_y = -1.0f / d.y;
        t_max_y   = (origin.y - (f32)y) * t_delta_y;
    } else {
        step_y    = 0;
        t_delta_y = CB_RAY_INF;
        t_max_y   = CB_RAY_INF;
    }

    if (d.z > 1e-6f) {
        step_z    = 1;
        t_delta_z = 1.0f / d.z;
        t_max_z   = ((f32)(z + 1) - origin.z) * t_delta_z;
    } else if (d.z < -1e-6f) {
        step_z    = -1;
        t_delta_z = -1.0f / d.z;
        t_max_z   = (origin.z - (f32)z) * t_delta_z;
    } else {
        step_z    = 0;
        t_delta_z = CB_RAY_INF;
        t_max_z   = CB_RAY_INF;
    }

    nx = 0;
    ny = 0;
    nz = 0;
    t  = 0.0f;

    while (t <= max_dist) {
        if (cb_world_in_bounds(x, y, z) &&
            cb_block_is_solid(cb_world_get_block(world, x, y, z))) {
            res.hit  = CB_TRUE;
            res.bx   = x;
            res.by   = y;
            res.bz   = z;
            res.nx   = nx;
            res.ny   = ny;
            res.nz   = nz;
            res.dist = t;
            return res;
        }

        if (t_max_x < t_max_y) {
            if (t_max_x < t_max_z) {
                t        = t_max_x;
                t_max_x += t_delta_x;
                x       += step_x;
                nx = -step_x; ny = 0; nz = 0;
            } else {
                t        = t_max_z;
                t_max_z += t_delta_z;
                z       += step_z;
                nx = 0; ny = 0; nz = -step_z;
            }
        } else {
            if (t_max_y < t_max_z) {
                t        = t_max_y;
                t_max_y += t_delta_y;
                y       += step_y;
                nx = 0; ny = -step_y; nz = 0;
            } else {
                t        = t_max_z;
                t_max_z += t_delta_z;
                z       += step_z;
                nx = 0; ny = 0; nz = -step_z;
            }
        }
    }

    return res;
}
