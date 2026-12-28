#ifndef CBLOCK_WORLD_RAYCAST_H
#define CBLOCK_WORLD_RAYCAST_H

#include "core/math.h"
#include "core/types.h"
#include "world/world.h"

typedef struct cb_raycast_hit {
    cb_bool hit;
    s32     bx;
    s32     by;
    s32     bz;
    s32     nx;
    s32     ny;
    s32     nz;
    f32     dist;
} cb_raycast_hit;

/* Amanatides & Woo 3D DDA voxel raycast against solid world blocks. */
cb_raycast_hit cb_world_raycast(const cb_world *world,
                                cb_vec3 origin,
                                cb_vec3 dir,
                                f32 max_dist);

#endif /* CBLOCK_WORLD_RAYCAST_H */
